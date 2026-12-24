#!/usr/bin/env python3
"""Regression tests: drives the built shell through a pipe and a pseudo-terminal.

Usage: python3 test/run_tests.py bin/myshell
"""
import os
import pty
import re
import signal
import subprocess
import sys
import tempfile
import threading
import time

SHELL = os.path.abspath(sys.argv[1])
failures = 0


def check(name, ok, detail=""):
    global failures
    print(("ok    " if ok else "FAIL  ") + name)
    if not ok:
        failures += 1
        print("      got: " + repr(detail)[-600:])


def environment(cwd):
    return dict(os.environ, HOME=cwd, TERM="dumb")


def run(cwd, *lines):
    """Feed lines through a pipe; return stdout+stderr without the prompts."""
    try:
        p = subprocess.run([SHELL], input="\n".join(lines) + "\n", text=True, cwd=cwd,
                           env=environment(cwd), stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=10)
    except subprocess.TimeoutExpired:
        return "TIMEOUT"
    return "\n".join(l for l in p.stdout.splitlines() if not re.match(r"\S+@\S+:.* > ", l))


class Terminal:
    def __init__(self, cwd):
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            os.chdir(cwd)
            os.execve(SHELL, [SHELL], environment(cwd))
        # Keep reading, as a real terminal does. On macOS the shell is otherwise
        # blocked in tcsetattr() until its pending output has been read.
        self.output = ""
        self.seen = 0
        self.reader = threading.Thread(target=self.read_all, daemon=True)
        self.reader.start()
        self.expect(" > ")

    def read_all(self):
        while True:
            try:
                data = os.read(self.fd, 4096)
            except OSError:
                return
            if not data:
                return
            self.output += data.decode(errors="replace")

    def send(self, text):
        os.write(self.fd, text.encode())

    def expect(self, text, timeout=4):
        """Wait for text in the output that no earlier call has returned."""
        end = time.time() + timeout
        while text not in self.output[self.seen:] and time.time() < end:
            time.sleep(0.02)
        out = self.output[self.seen:]
        self.seen += len(out)
        return text in out, out

    def close(self):
        os.kill(self.pid, signal.SIGKILL)
        os.close(self.fd)
        os.waitpid(self.pid, 0)


def test_commands(d):
    def has(name, lines, want):
        out = run(d, *lines)
        check(name, want in out, out)

    def file_is(name, line, want, file="out"):
        path = os.path.join(d, file)
        if os.path.exists(path):
            os.remove(path)
        out = run(d, line)
        got = open(path).read() if os.path.exists(path) else "no file; " + out
        check(name, got == want, got)

    file_is("redirect without spaces", "/bin/echo hi>out", "hi\n")
    file_is("redirect a built-in", "echo hi > out", "hi\n")
    file_is("append", "echo a > out ; echo b >> out", "a\nb\n")
    file_is("quotes and operators inside them", "echo \"a  b\" 'c|d;e>f' > out", "a  b c|d;e>f\n")
    file_is("escaped space", r"echo a\ \ b > out", "a  b\n")
    file_is("redirect alone creates the file", "> out", "")
    file_is("built-ins inside a pipeline", "echo one | cat | cat > out", "one\n")
    file_is("cd in a redirected list", "cd sub > /dev/null ; pwd > ../out",
            os.path.realpath(d) + "/sub\n")
    file_is("tilde path", "echo x > ~/out", "x\n")

    has("output returns to normal after a redirect", ["echo a > out", "echo visible"], "\nvisible")
    has("missing input file", ["cat < nope", "echo alive"], "\nalive")
    has("unknown command", ["nosuchcmd_x", "echo alive"], "nosuchcmd_x: command not found")
    has("lone & is an error", ["&", "echo alive"], "syntax error")
    has("missing file name is an error", ["echo hi >"], "syntax error")
    has("dangling pipe is an error", ["echo hi |"], "syntax error")
    has("unclosed quote is an error", ["echo 'hi"], "syntax error")
    has("2> is refused, not misread", ["echo hi 2> err"], "syntax error")
    has("pinfo with a bad PID keeps the shell alive", ["pinfo abc", "echo alive"], "\nalive")
    has("pinfo with a missing PID", ["pinfo 99999999", "echo alive"], "not found")
    has("pinfo of the shell", ["pinfo"], "Process Status -- Running")
    has("cd without HOME", ["/usr/bin/env -u HOME " + SHELL + " < in", "echo alive"], "HOME is not set")
    has("history is a real built-in", ["echo marker", "history | grep marker"], "echo marker")
    has("history with a bad count", ["history abc"], "Usage: history")
    has("search finds", ["search deep"], "True")
    has("search misses", ["search nothere"], "False")

    out = run(d, "ls -a sub")
    check("ls is sorted", out.split()[-4:] == [".hidden", "a", "b", "deep"], out)
    has("ls shows a hidden file by name", ["ls sub/.hidden"], "sub/.hidden")
    has("ls -l shows a broken link", ["ls -l links"], "broken -> nowhere")
    out = run(d, "pwd", "sleep 0.1 &", "echo x | cat", "echo y")
    check("no output is printed twice", out.count(os.path.realpath(d)) == 1, out)

    start = time.time()
    run(d, "sleep 0.1 &", "sleep 1 | sleep 1")
    check("a pipeline waits for its own processes", time.time() - start >= 1, time.time() - start)


def test_terminal(d):
    t = Terminal(d)

    def step(name, send, want):
        time.sleep(0.3)
        t.send(send)
        ok, out = t.expect(want)
        check(name, ok, out)
        return out

    step("Ctrl-C clears the line", "garbage\x03echo o''k1\n", "ok1")
    t.send("sleep 20\n")
    step("Ctrl-C interrupts a command", "\x03", "interrupted")
    t.send("sleep 20 | cat\n")
    step("Ctrl-C interrupts a pipeline", "\x03", "interrupted")
    step("shell works afterwards", "echo o''k2\n", "ok2")
    t.send("sleep 20 | cat\n")
    step("Ctrl-Z stops a pipeline", "\x1a", "stopped")
    step("Ctrl-Z at the prompt is harmless", "\x1aecho o''k3\n", "ok3")

    step("a background pipeline doesn't block", "sleep 6 | cat &\necho o''k4\n", "ok4")
    out = step("background job starts", "sleep 21 &\n", "PID: ")
    out += t.expect(" > ")[1]
    pid = int(re.search(r"PID: (\d+)", out).group(1))
    t.send("sleep 20\n")
    step("(interrupt next to a background job)", "\x03", "interrupted")
    try:
        os.kill(pid, 0)
        alive = subprocess.run(["ps", "-o", "stat=", "-p", str(pid)], capture_output=True, text=True).stdout
        check("Ctrl-C leaves background jobs alone", alive.strip()[:1] == "S", alive)
        os.kill(pid, signal.SIGKILL)
    except ProcessLookupError:
        check("Ctrl-C leaves background jobs alone", False, "it was killed")
    time.sleep(0.2)
    t.send("\n")
    time.sleep(0.3)
    ps = subprocess.run(["ps", "-o", "stat=", "-p", str(pid)], capture_output=True, text=True).stdout
    check("finished background jobs are reaped", ps.strip() == "", ps)

    # No pause: Ctrl-C lands anywhere between Enter and the command starting.
    for delay in (0, 0.0005, 0.001, 0.002, 0.005) * 4:
        t.send("sleep 20\n")
        time.sleep(delay)
        t.send("\x03")
        time.sleep(0.1)
    step("Ctrl-C right after Enter", "echo o''k5\n", "ok5")

    step("Tab completes built-ins", "pinf\t\n", "Process Status")
    step("Tab completes paths", "cat sub/de\t\n", "deep-content")
    step("Tab completes a command after a pipe", "echo x | sear\t\n", "Usage: search")
    time.sleep(0.3)
    t.send("\x04")
    time.sleep(0.5)
    done, status = os.waitpid(t.pid, os.WNOHANG)
    check("Ctrl-D exits cleanly", done != 0 and status == 0, (done, status))
    if done == 0:
        t.close()


with tempfile.TemporaryDirectory() as tmp:
    os.makedirs(tmp + "/sub")
    os.makedirs(tmp + "/links")
    os.symlink("nowhere", tmp + "/links/broken")
    for name in (".hidden", "b", "a"):
        open(tmp + "/sub/" + name, "w").close()
    with open(tmp + "/sub/deep", "w") as f:
        f.write("deep-content\n")
    with open(tmp + "/in", "w") as f:
        f.write("cd\n")
    test_commands(tmp)
    test_terminal(tmp)

print("\n%s" % ("All tests passed." if not failures else "%d test(s) failed." % failures))
sys.exit(1 if failures else 0)
