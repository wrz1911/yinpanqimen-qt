#!/usr/bin/env python3
"""通过 KWin 脚本 API 查找/激活窗口（KDE Plasma 6 Wayland）。

做法与 kdotool 相同：临时生成一个 KWin 脚本，经 /Scripting 的 loadScript
加载并 run，脚本用 callDBus 把 JSON 结果回传到本进程的临时 D-Bus 对象。
只使用会话 D-Bus；调用方必须处在用户的 Wayland 会话环境里。

命令行：
  kwin_window.py list [--pid PID] [--caption TEXT]
  kwin_window.py activate [--pid PID] [--caption TEXT] [--wait 秒]
  kwin_window.py resize --pid PID --width W --height H [--x X --y Y]
  kwin_window.py wait-gone [--pid PID] [--caption TEXT] [--wait 秒]
"""

from __future__ import annotations

import argparse
import json
import os
import sys
import tempfile
import time
from typing import Any

import gi

gi.require_version("Gio", "2.0")
from gi.repository import Gio, GLib  # noqa: E402

KWIN_BUS = "org.kde.KWin"
SCRIPTING_PATH = "/Scripting"
SCRIPTING_IFACE = "org.kde.kwin.Scripting"
SCRIPT_IFACE = "org.kde.kwin.Script"

CALLBACK_PATH = "/QimenWindowTest"
CALLBACK_IFACE = "org.qimen.WindowTest"
CALLBACK_XML = f"""
<node>
  <interface name="{CALLBACK_IFACE}">
    <method name="Report">
      <arg type="s" direction="in"/>
    </method>
  </interface>
</node>
"""

SCRIPT_COMMON = r"""
function qimen_windows() {
    if (typeof workspace.windowList === "function") return workspace.windowList();
    if (typeof workspace.clientList === "function") return workspace.clientList();
    return [];
}
function qimen_info(w) {
    var fg = w.frameGeometry || null;
    return {
        id: String(w.internalId),
        caption: String(w.caption || ""),
        class: String(w.resourceClass || ""),
        name: String(w.resourceName || ""),
        role: String(w.windowRole || ""),
        pid: Number(w.pid || 0),
        active: workspace.activeWindow === w,
        minimized: !!w.minimized,
        x: Number(w.x || 0),
        y: Number(w.y || 0),
        width: Number(w.width || 0),
        height: Number(w.height || 0),
        frame: fg ? {x: Number(fg.x || 0), y: Number(fg.y || 0),
                     width: Number(fg.width || 0), height: Number(fg.height || 0)} : null
    };
}
function qimen_match(w, pid, caption) {
    if (pid !== null && Number(w.pid || 0) !== pid) return false;
    if (caption !== null && String(w.caption || "").indexOf(caption) < 0) return false;
    return true;
}
"""

SCRIPT_LIST = """
var found = [];
var windows = qimen_windows();
for (var i = 0; i < windows.length; ++i) {
    if (qimen_match(windows[i], %s, %s)) found.push(qimen_info(windows[i]));
}
qimen_report(JSON.stringify({ok: true, windows: found}));
""".strip()

SCRIPT_ACTIVATE = """
var target = null;
var windows = qimen_windows();
for (var i = 0; i < windows.length; ++i) {
    if (qimen_match(windows[i], %s, %s)) { target = windows[i]; break; }
}
if (target === null) {
    qimen_report(JSON.stringify({ok: true, found: false, window: null}));
} else {
    if (target.minimized) target.minimized = false;
    workspace.activeWindow = target;
    if (typeof workspace.raiseWindow === "function") workspace.raiseWindow(target);
    qimen_report(JSON.stringify({ok: true, found: true, window: qimen_info(target)}));
}
""".strip()

SCRIPT_RESIZE = """
var target = null;
var windows = qimen_windows();
for (var i = 0; i < windows.length; ++i) {
    if (qimen_match(windows[i], %s, %s)) { target = windows[i]; break; }
}
if (target === null) {
    qimen_report(JSON.stringify({ok: true, found: false, window: null}));
} else {
    target.frameGeometry = {x: %d, y: %d, width: %d, height: %d};
    qimen_report(JSON.stringify({ok: true, found: true, window: qimen_info(target)}));
}
""".strip()


class KWinError(RuntimeError):
    pass


def _session_connection() -> Gio.DBusConnection:
    try:
        return Gio.bus_get_sync(Gio.BusType.SESSION, None)
    except GLib.Error as error:
        raise KWinError(f"无法连接会话 D-Bus：{error.message}") from error


def _call(conn: Gio.DBusConnection, path: str, iface: str, method: str,
          args: GLib.Variant | None, reply: str | None, timeout_ms: int = 5000):
    try:
        return conn.call_sync(
            KWIN_BUS, path, iface, method, args,
            GLib.VariantType.new(reply) if reply else None,
            Gio.DBusCallFlags.NONE, timeout_ms, None)
    except GLib.Error as error:
        raise KWinError(f"KWin D-Bus 调用失败：{method}: {error.message}") from error


def _run_script(body: str, timeout: float = 5.0) -> dict[str, Any]:
    conn = _session_connection()
    unique = conn.get_unique_name()
    state: dict[str, Any] = {"done": False, "message": None}
    loop = GLib.MainLoop()

    def on_call(connection, sender, object_path, interface_name, method_name,
                parameters, invocation):
        if method_name != "Report":
            invocation.return_value(None)
            return
        message = parameters.unpack()[0]
        if not state["done"]:
            state["done"] = True
            state["message"] = message
            loop.quit()
        invocation.return_value(None)

    node = Gio.DBusNodeInfo.new_for_xml(CALLBACK_XML)
    registration = conn.register_object(
        CALLBACK_PATH, node.interfaces[0], on_call, None, None)

    script = SCRIPT_COMMON + f"""
function qimen_report(message) {{
    callDBus({json.dumps(unique)}, {json.dumps(CALLBACK_PATH)},
             {json.dumps(CALLBACK_IFACE)}, "Report", String(message));
}}
try {{
{body}
}} catch (e) {{
    qimen_report(JSON.stringify({{ok: false, error: String(e)}}));
}}
"""
    script_name = f"qimen-window-{os.getpid()}-{time.monotonic_ns()}"
    handle = tempfile.NamedTemporaryFile(
        "w", prefix="qimen-kwin-", suffix=".js", delete=False)
    try:
        handle.write(script)
        handle.close()
        reply = _call(
            conn, SCRIPTING_PATH, SCRIPTING_IFACE, "loadScript",
            GLib.Variant("(ss)", (handle.name, script_name)), "(i)")
        script_id = reply.unpack()[0]
        if script_id < 0:
            raise KWinError(f"KWin 拒绝加载脚本（id={script_id}）")
        script_path = f"/Scripting/Script{script_id}"
        _call(conn, script_path, SCRIPT_IFACE, "run", None, None)

        timed_out = {"value": False}

        def on_timeout() -> bool:
            timed_out["value"] = True
            loop.quit()
            return False

        timeout_id = GLib.timeout_add(int(timeout * 1000), on_timeout)
        if not state["done"]:
            loop.run()
        if not timed_out["value"]:
            GLib.source_remove(timeout_id)
        try:
            _call(conn, script_path, SCRIPT_IFACE, "stop", None, None)
        except KWinError:
            pass
        try:
            _call(conn, SCRIPTING_PATH, SCRIPTING_IFACE, "unloadScript",
                  GLib.Variant("(s)", (script_name,)), "(b)")
        except KWinError:
            pass
        if timed_out["value"]:
            raise KWinError("等待 KWin 脚本结果超时")
        if state["message"] is None:
            raise KWinError("KWin 脚本没有返回结果")
        try:
            result = json.loads(state["message"])
        except json.JSONDecodeError as error:
            raise KWinError(f"KWin 脚本返回了非法 JSON：{state['message']!r}") from error
        if not result.get("ok"):
            raise KWinError(f"KWin 脚本执行失败：{result.get('error', '未知错误')}")
        return result
    finally:
        try:
            os.unlink(handle.name)
        except OSError:
            pass
        try:
            conn.unregister_object(registration)
        except (GLib.Error, AttributeError):
            pass


def _arg(value: int | str | None) -> str:
    return "null" if value is None else json.dumps(value)


def list_windows(pid: int | None = None, caption: str | None = None) -> list[dict[str, Any]]:
    body = SCRIPT_LIST % (_arg(pid), _arg(caption))
    return list(_run_script(body)["windows"])


def activate_window(pid: int | None = None, caption: str | None = None,
                    timeout: float = 5.0) -> dict[str, Any]:
    body = SCRIPT_ACTIVATE % (_arg(pid), _arg(caption))
    deadline = time.monotonic() + max(0.0, timeout)
    while True:
        result = _run_script(body)
        if result.get("found"):
            return result["window"]
        if time.monotonic() >= deadline:
            raise KWinError(f"未找到窗口（pid={pid}, caption={caption!r}）")
        time.sleep(0.15)


def resize_window(pid: int | None, width: int, height: int, x: int = 80, y: int = 40,
                  caption: str | None = None, timeout: float = 5.0) -> dict[str, Any]:
    """用 KWin 脚本把窗口 frameGeometry 设为逻辑像素尺寸（测试自适应布局用）。"""
    body = SCRIPT_RESIZE % (_arg(pid), _arg(caption), x, y, width, height)
    deadline = time.monotonic() + max(0.0, timeout)
    while True:
        result = _run_script(body)
        if result.get("found"):
            return result["window"]
        if time.monotonic() >= deadline:
            raise KWinError(f"未找到窗口（pid={pid}, caption={caption!r}）")
        time.sleep(0.15)


def wait_for_window(pid: int | None = None, caption: str | None = None,
                    timeout: float = 5.0, absent: bool = False) -> list[dict[str, Any]]:
    deadline = time.monotonic() + max(0.0, timeout)
    while True:
        windows = list_windows(pid, caption)
        matched = (not windows) if absent else bool(windows)
        if matched:
            return windows
        if time.monotonic() >= deadline:
            state = "消失" if absent else "出现"
            raise KWinError(f"等待窗口{state}超时（pid={pid}, caption={caption!r}）")
        time.sleep(0.15)


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("list", "activate", "wait-gone"):
        command = sub.add_parser(name)
        command.add_argument("--pid", type=int)
        command.add_argument("--caption")
        if name != "list":
            command.add_argument("--wait", type=float, default=5.0)
    resize = sub.add_parser("resize")
    resize.add_argument("--pid", type=int)
    resize.add_argument("--caption")
    resize.add_argument("--width", type=int, required=True)
    resize.add_argument("--height", type=int, required=True)
    resize.add_argument("--x", type=int, default=80)
    resize.add_argument("--y", type=int, default=40)
    resize.add_argument("--wait", type=float, default=5.0)
    args = parser.parse_args(argv)
    try:
        if args.command == "list":
            print(json.dumps(list_windows(args.pid, args.caption),
                             ensure_ascii=False, indent=2))
        elif args.command == "activate":
            window = activate_window(args.pid, args.caption, args.wait)
            print(json.dumps(window, ensure_ascii=False, indent=2))
        elif args.command == "resize":
            window = resize_window(args.pid, args.width, args.height,
                                   args.x, args.y, args.caption, args.wait)
            print(json.dumps(window, ensure_ascii=False, indent=2))
        else:
            wait_for_window(args.pid, args.caption, args.wait, absent=True)
            print("window gone")
    except KWinError as error:
        print(f"kwin_window: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
