#!/usr/bin/env python3
"""真实 Wayland 桌面验收（KDE Plasma 6 / KWin）。

与离屏测试不同，这里所有窗口都在用户真实 Wayland 会话中显示：
  * 窗口查找/激活：KWin Scripting D-Bus（tools/kwin_window.py）；
  * 截图：Spectacle 后台模式抓活动窗口（真实合成器输出、真实缩放）；
  * 真实键盘注入：私有 ydotoold + ydotool（按需启动，用完即停）；
  * Qt 交互测试：qimen_ui_interaction_tests 在真实 Wayland QPA 下运行；
  * 紧凑布局：KWin 脚本把窗口压到 1200×700 / 1256×672 验证自缩放自适应。

必须通过 tools/test_on_demand.sh desktop 在用户会话里运行；本脚本要求
WAYLAND_DISPLAY / XDG_RUNTIME_DIR / DBUS_SESSION_BUS_ADDRESS 已存在。

测试实例使用临时 HOME / XDG_CONFIG_HOME / XDG_DATA_HOME / XDG_CACHE_HOME 和
临时 XDG_RUNTIME_DIR（其中 wayland-1 是指向真实 socket 的符号链接），因此
不会与用户正在运行的应用共享配置或单实例 socket；DBus 仍连接真实会话总线。
"""

from __future__ import annotations

import argparse
import os
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
import time
from datetime import datetime
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import kwin_window  # noqa: E402

APP_CAPTION = "阴盘奇门遁甲"
SAVE_DIALOG_CAPTION = "保存到历史"
PAN_SLUGS = {1: "shi", 2: "ke", 3: "xin", 4: "shanxiang", 5: "chuanren", 6: "mingli"}

# Linux input-event-codes（/usr/include/linux/input-event-codes.h）
KEY_ESC = 1
KEY_S = 31
KEY_LEFTCTRL = 29


class DesktopError(RuntimeError):
    pass


def log(message: str) -> None:
    print(message, flush=True)


def png_size(path: Path) -> tuple[int, int]:
    try:
        head = path.open("rb").read(24)
    except OSError as error:
        raise DesktopError(f"读取截图失败：{path}: {error}") from error
    if len(head) < 24 or head[:8] != b"\x89PNG\r\n\x1a\n":
        raise DesktopError(f"不是有效 PNG：{path}")
    width, height = struct.unpack(">II", head[16:24])
    if width <= 0 or height <= 0:
        raise DesktopError(f"截图尺寸非法：{path} ({width}x{height})")
    return width, height


def tail_text(path: Path, limit: int = 30) -> str:
    try:
        lines = path.read_text(errors="replace").splitlines()
    except OSError:
        return ""
    return "\n".join(lines[-limit:])


class Isolation:
    """在真实会话里给被测应用/测试进程一套临时用户目录。"""

    def __init__(self, session_env: dict[str, str]) -> None:
        self.session_env = session_env
        self.root = Path(tempfile.mkdtemp(prefix="qimen-desktop-"))
        self.home = self.root / "home"
        self.runtime = self.root / "runtime"
        for directory in (self.home, self.root / "data", self.root / "config",
                          self.root / "cache"):
            directory.mkdir(parents=True, exist_ok=True)
        (self.home / "Documents").mkdir(parents=True, exist_ok=True)
        self.runtime.mkdir(mode=0o700, exist_ok=True)
        os.chmod(self.runtime, 0o700)

        wayland = session_env["WAYLAND_DISPLAY"]
        source = Path(wayland)
        if not wayland.startswith("/"):
            source = Path(session_env["XDG_RUNTIME_DIR"]) / wayland
        self.wayland_name = source.name
        (self.runtime / self.wayland_name).symlink_to(source)

        self.env = session_env.copy()
        self.env.update({
            "HOME": str(self.home),
            "XDG_RUNTIME_DIR": str(self.runtime),
            "XDG_DATA_HOME": str(self.root / "data"),
            "XDG_CONFIG_HOME": str(self.root / "config"),
            "XDG_CACHE_HOME": str(self.root / "cache"),
            "WAYLAND_DISPLAY": self.wayland_name,
            "QT_QPA_PLATFORM": "wayland",
        })
        # DBUS_SESSION_BUS_ADDRESS 保持真实会话总线，Qt 的 KDE 平台主题仍可用。

    def cleanup(self) -> None:
        shutil.rmtree(self.root, ignore_errors=True)


def make_log(out_dir: Path, name: str):
    return (out_dir / name).open("wb")


class AppProcess:
    def __init__(self, binary: Path, args: list[str], env: dict[str, str],
                 log_path: Path) -> None:
        self.log_path = log_path
        self._log = make_log(log_path.parent, log_path.name)
        self.proc = subprocess.Popen(
            [str(binary), *args], env=env, cwd=str(ROOT),
            stdout=self._log, stderr=subprocess.STDOUT)

    def close(self) -> None:
        if self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=4)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait(timeout=4)
        self._log.close()


def wait_main_window(pid: int, timeout: float) -> dict[str, Any]:
    deadline = time.monotonic() + timeout
    while True:
        for window in kwin_window.list_windows(pid=pid):
            if window.get("caption", "").startswith(APP_CAPTION):
                return window
        if time.monotonic() >= deadline:
            raise DesktopError(f"等待应用主窗口超时（pid={pid}）")
        time.sleep(0.15)


def wait_main_active(pid: int, timeout: float = 4.0) -> dict[str, Any]:
    deadline = time.monotonic() + timeout
    while True:
        for window in kwin_window.list_windows(pid=pid):
            if window.get("caption", "").startswith(APP_CAPTION) and window.get("active"):
                return window
        if time.monotonic() >= deadline:
            raise DesktopError(f"应用主窗口未被激活（pid={pid}）")
        time.sleep(0.1)


def activate_app(pid: int) -> dict[str, Any]:
    try:
        kwin_window.activate_window(pid=pid, caption=None, timeout=6.0)
    except kwin_window.KWinError as error:
        raise DesktopError(str(error)) from error
    time.sleep(0.35)
    return wait_main_active(pid)


def capture_active_window(out_path: Path, timeout: float = 15.0) -> tuple[int, int]:
    if out_path.exists():
        out_path.unlink()
    try:
        finished = subprocess.run(
            ["spectacle", "-b", "-n", "-a", "-e", "-S", "-o", str(out_path)],
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, timeout=20)
    except subprocess.TimeoutExpired as error:
        raise DesktopError("Spectacle 截图超时") from error
    deadline = time.monotonic() + timeout
    last_error = ""
    while time.monotonic() < deadline:
        if out_path.exists() and out_path.stat().st_size > 0:
            try:
                return png_size(out_path)
            except DesktopError as error:
                last_error = str(error)
        time.sleep(0.1)
    raise DesktopError(
        f"Spectacle 未产生截图：{out_path}（exit={finished.returncode}，"
        f"stderr={finished.stderr.strip()}，{last_error}）")


def run_app_scenario(isolation: Isolation, binary: Path, out_dir: Path, name: str,
                     args: list[str], settle: float, activate: bool = True) -> dict[str, Any]:
    app = AppProcess(binary, args, isolation.env, out_dir / f"{name}.log")
    try:
        window = wait_main_window(app.proc.pid, timeout=10.0)
        if activate:
            window = activate_app(app.proc.pid)
        time.sleep(settle)
        width, height = capture_active_window(out_dir / f"{name}.png")
        return {"pid": app.proc.pid, "window": window, "png": (width, height)}
    finally:
        app.close()


def ydotool_key(env: dict[str, str], *codes: str) -> None:
    try:
        subprocess.run(["ydotool", "key", *codes], env=env, check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True,
                       timeout=10)
    except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
        stderr = getattr(error, "stderr", "") or str(error)
        raise DesktopError(f"ydotool 注入失败：{stderr.strip()}") from error


def run_input_scenario(isolation: Isolation, binary: Path, out_dir: Path) -> dict[str, Any]:
    socket = isolation.root / "ydotool.sock"
    tool_env = os.environ.copy()
    tool_env["YDOTOOL_SOCKET"] = str(socket)
    daemon_log = make_log(out_dir, "ydotoold.log")
    daemon = subprocess.Popen(
        ["ydotoold", f"--socket-path={socket}", "--socket-perm=0600"],
        env=tool_env, cwd=str(ROOT), stdout=daemon_log, stderr=subprocess.STDOUT)
    app: AppProcess | None = None
    try:
        deadline = time.monotonic() + 5.0
        while time.monotonic() < deadline:
            if daemon.poll() is not None:
                break
            try:
                if stat.S_ISSOCK(socket.stat().st_mode):
                    break
            except FileNotFoundError:
                pass
            time.sleep(0.1)
        if daemon.poll() is not None or not socket.exists():
            raise DesktopError(
                f"ydotoold 启动失败（/dev/uinput 权限？）\n{tail_text(out_dir / 'ydotoold.log')}")

        app = AppProcess(
            binary, ["--full", "--theme", "light", "--pan", "1"],
            isolation.env, out_dir / "input.log")
        window = wait_main_window(app.proc.pid, timeout=10.0)
        activate_app(app.proc.pid)
        time.sleep(0.35)

        # 真实键盘输入：Ctrl+S 应打开保存对话框（普通 toplevel，可被 KWin 看到）。
        ydotool_key(tool_env, f"{KEY_LEFTCTRL}:1", f"{KEY_S}:1",
                    f"{KEY_S}:0", f"{KEY_LEFTCTRL}:0")
        try:
            dialog = kwin_window.wait_for_window(
                pid=app.proc.pid, caption=SAVE_DIALOG_CAPTION, timeout=5.0)
        except kwin_window.KWinError as error:
            raise DesktopError(f"Ctrl+S 没有打开保存对话框：{error}") from error
        try:
            kwin_window.activate_window(
                pid=app.proc.pid, caption=SAVE_DIALOG_CAPTION, timeout=2.0)
        except kwin_window.KWinError:
            pass
        time.sleep(0.3)
        dialog_png = capture_active_window(out_dir / "input-save-dialog.png")

        # Esc 关闭对话框，验证它确实从 KWin 窗口列表消失。
        ydotool_key(tool_env, f"{KEY_ESC}:1", f"{KEY_ESC}:0")
        try:
            kwin_window.wait_for_window(
                pid=app.proc.pid, caption=SAVE_DIALOG_CAPTION, timeout=4.0, absent=True)
        except kwin_window.KWinError as error:
            raise DesktopError(f"Esc 未能关闭保存对话框：{error}") from error
        if not any(w.get("caption", "").startswith(APP_CAPTION) and w.get("active")
                   for w in kwin_window.list_windows(pid=app.proc.pid)):
            activate_app(app.proc.pid)

        return {"window": window, "dialog_windows": len(dialog), "dialog_png": dialog_png}
    finally:
        if daemon.poll() is None:
            daemon.terminate()
            try:
                daemon.wait(timeout=3)
            except subprocess.TimeoutExpired:
                daemon.kill()
                daemon.wait(timeout=3)
        daemon_log.close()
        if app is not None:
            app.close()


def run_qt_ui_tests(isolation: Isolation, build_dir: Path, out_dir: Path) -> float:
    binary = build_dir / "tests" / "ui" / "qimen_ui_interaction_tests"
    if not binary.is_file():
        raise DesktopError(f"缺少测试二进制：{binary}（先构建 build 目录）")
    log_path = out_dir / "qt-ui-interaction.log"
    started = time.monotonic()
    with log_path.open("wb") as log_file:
        try:
            finished = subprocess.run(
                [str(binary)], env=isolation.env, cwd=str(ROOT),
                stdout=log_file, stderr=subprocess.STDOUT, timeout=240)
        except subprocess.TimeoutExpired as error:
            raise DesktopError(f"Qt UI 交互测试超时：{log_path}") from error
    if finished.returncode != 0:
        raise DesktopError(
            f"Qt UI 交互测试失败（exit={finished.returncode}）：{log_path}\n"
            f"{tail_text(log_path)}")
    return time.monotonic() - started


def run_layout_scenarios(isolation: Isolation, binary: Path,
                         out_dir: Path) -> dict[str, tuple[int, int]]:
    """模拟 1080p@150% 的最低逻辑工作区（内容约 1256×672）与 1200 宽窗口。"""
    scenarios = [
        ("layout-1200x700-shi",
         ["--full", "--theme", "light", "--pan", "1"], 1204, 732),
        ("layout-1200x700-mingli",
         ["--full", "--theme", "light", "--pan", "6",
          "--birth", "1992-12-06 08:00"], 1204, 732),
        ("layout-1256x672-mingli",
         ["--full", "--theme", "light", "--pan", "6",
          "--birth", "1992-12-06 08:00"], 1260, 704),
        ("layout-1256x672-mini-shi",
         ["--mini", "--theme", "light", "--pan", "1"], 1260, 704),
    ]
    sizes: dict[str, tuple[int, int]] = {}
    for name, app_args, width, height in scenarios:
        app = AppProcess(binary, app_args, isolation.env, out_dir / f"{name}.log")
        try:
            wait_main_window(app.proc.pid, timeout=10.0)
            activate_app(app.proc.pid)
            try:
                kwin_window.resize_window(
                    app.proc.pid, width, height, x=80, y=40, caption=APP_CAPTION)
            except kwin_window.KWinError as error:
                raise DesktopError(str(error)) from error
            time.sleep(0.8)
            kwin_window.activate_window(pid=app.proc.pid, caption=None, timeout=3.0)
            time.sleep(0.35)
            sizes[name] = capture_active_window(out_dir / f"{name}.png")
        finally:
            app.close()
    return sizes


def preflight(wanted: set[str], build_dir: Path, app_binary: Path) -> None:
    missing_env = [name for name in ("WAYLAND_DISPLAY", "XDG_RUNTIME_DIR",
                                     "DBUS_SESSION_BUS_ADDRESS")
                   if not os.environ.get(name)]
    if missing_env:
        raise DesktopError(
            "缺少会话环境变量: " + ", ".join(missing_env) +
            "；请通过 ./tools/test_on_demand.sh desktop 启动（它负责进入用户会话），"
            "不要在没有桌面环境的 shell 中直接运行本脚本")
    if os.environ.get("XDG_SESSION_TYPE") != "wayland":
        raise DesktopError("桌面验收只支持真实 Wayland 会话")
    tools: list[str] = []
    if wanted & {"screens", "layout"}:
        tools += ["spectacle"]
    if "input" in wanted:
        tools += ["ydotool", "ydotoold"]
    for tool in tools:
        if shutil.which(tool) is None:
            raise DesktopError(f"缺少必需工具：{tool}")
    if "input" in wanted and not os.access("/dev/uinput", os.W_OK):
        raise DesktopError("/dev/uinput 不可写：需要 input 组或 ACL 写入权限")
    if wanted & {"screens", "input", "layout"} and not app_binary.is_file():
        raise DesktopError(f"缺少应用二进制：{app_binary}（先构建 build 目录）")
    if "qt" in wanted and not (
            build_dir / "tests" / "ui" / "qimen_ui_interaction_tests").is_file():
        raise DesktopError("缺少 qimen_ui_interaction_tests（先构建 build 目录）")
    if wanted & {"screens", "input", "layout"}:
        try:
            kwin_window.list_windows(pid=-1)
        except kwin_window.KWinError as error:
            raise DesktopError(f"KWin Scripting 接口不可用：{error}") from error


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", default=str(ROOT / "build"))
    parser.add_argument("--app", dest="app_binary", default=None)
    parser.add_argument("--out-dir", default=None)
    parser.add_argument("--only", action="append",
                        choices=["screens", "input", "qt", "layout"],
                        help="只跑指定部分（可重复；默认全部）")
    return parser.parse_args(argv)


def main(argv: list[str]) -> int:
    args = parse_args(argv)
    build_dir = Path(args.build_dir).resolve()
    app_binary = (Path(args.app_binary).resolve() if args.app_binary
                  else build_dir / "app" / "qimen_app")
    wanted = set(args.only) if args.only else {"screens", "input", "qt", "layout"}
    out_dir = (Path(args.out_dir).resolve() if args.out_dir else
               ROOT / ".tmp" / "desktop" / datetime.now().strftime("%Y%m%d-%H%M%S"))
    out_dir.mkdir(parents=True, exist_ok=True)

    try:
        preflight(wanted, build_dir, app_binary)
    except DesktopError as error:
        print(f"desktop_test: {error}", file=sys.stderr)
        return 1

    isolation = Isolation(os.environ)
    failures: list[str] = []
    try:
        log(f"真实桌面验收：{out_dir}")
        log(f"  Wayland={os.environ.get('WAYLAND_DISPLAY')} "
            f"会话={os.environ.get('XDG_SESSION_TYPE')} "
            f"缩放/输出由 KWin 与会话环境决定")

        if "screens" in wanted:
            scenarios: list[tuple[str, list[str], float]] = []
            for pan in range(1, 7):
                extra = ["--birth", "1992-12-06 08:00"] if pan == 6 else []
                scenarios.append((
                    f"pan-{pan}-{PAN_SLUGS[pan]}",
                    ["--full", "--theme", "light", "--pan", str(pan), *extra], 0.5))
            scenarios.append(("dark-pan-1",
                              ["--full", "--theme", "dark", "--pan", "1"], 0.5))
            scenarios.append(("mini",
                              ["--mini", "--theme", "light", "--pan", "1"], 0.6))
            scenarios.append(("mini-full",
                              ["--mini", "--toggle-full", "--theme", "light",
                               "--pan", "1"], 1.6))
            for name, app_args, settle in scenarios:
                try:
                    result = run_app_scenario(
                        isolation, app_binary, out_dir, name, app_args, settle)
                    width, height = result["png"]
                    log(f"  [ok] {name}: {width}x{height} 像素，"
                        f"窗口逻辑尺寸 {result['window'].get('width')}x"
                        f"{result['window'].get('height')}")
                except Exception as error:  # noqa: BLE001 - 汇总后续场景继续跑
                    failures.append(f"{name}: {error}")
                    log(f"  [fail] {name}: {error}")

        if "input" in wanted:
            try:
                result = run_input_scenario(isolation, app_binary, out_dir)
                log(f"  [ok] input: Ctrl+S 打开保存对话框 -> Esc 关闭；"
                    f"截图 {result['dialog_png'][0]}x{result['dialog_png'][1]}")
            except Exception as error:  # noqa: BLE001
                failures.append(f"input: {error}")
                log(f"  [fail] input: {error}")

        if "layout" in wanted:
            try:
                sizes = run_layout_scenarios(isolation, app_binary, out_dir)
                for name, (width, height) in sizes.items():
                    log(f"  [ok] {name}: {width}x{height} 像素")
            except Exception as error:  # noqa: BLE001
                failures.append(f"layout: {error}")
                log(f"  [fail] layout: {error}")

        if "qt" in wanted:
            try:
                elapsed = run_qt_ui_tests(isolation, build_dir, out_dir)
                log(f"  [ok] qt-ui-interaction: {elapsed:.1f} 秒")
            except Exception as error:  # noqa: BLE001
                failures.append(f"qt: {error}")
                log(f"  [fail] qt: {error}")
    finally:
        isolation.cleanup()

    if failures:
        print(f"desktop_test: {len(failures)} 项失败：", file=sys.stderr)
        for failure in failures:
            print(f"  - {failure}", file=sys.stderr)
        print(f"产物目录：{out_dir}", file=sys.stderr)
        return 1
    log(f"真实桌面验收通过；产物目录：{out_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
