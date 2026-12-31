# Shared window-focus routine for every driver.
#
# SetForegroundWindow from a background process silently fails while another
# window holds the foreground lock, and every keystroke then goes to that other
# window: the report looks clean and the keys are simply gone. That is what
# emptied the basics key test. The routine lived in one driver at a time (items
# first, basics last) and each driver that lacked it produced a void run, so it
# lives here and every driver dot-sources this file.
#
# Ensure-Focus returns $true only when the window really holds the foreground.
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class FocusWin {
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, IntPtr pid);
  [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint idAttach, uint idAttachTo, bool fAttach);
  [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
  public static bool EnsureFocus(IntPtr h) {
    if (GetForegroundWindow() == h) return true;
    for (int i = 0; i < 3; i++) {
      SetForegroundWindow(h);
      System.Threading.Thread.Sleep(150);
      if (GetForegroundWindow() == h) return true;
      IntPtr fg = GetForegroundWindow();
      if (fg != IntPtr.Zero) {
        uint ft = GetWindowThreadProcessId(fg, IntPtr.Zero);
        uint mt = GetCurrentThreadId();
        if (ft != mt) {
          AttachThreadInput(mt, ft, true);
          SetForegroundWindow(h);
          System.Threading.Thread.Sleep(120);
          AttachThreadInput(mt, ft, false);
          if (GetForegroundWindow() == h) return true;
        }
      }
      ShowWindow(h, 9);
      System.Threading.Thread.Sleep(120);
      SetForegroundWindow(h);
      System.Threading.Thread.Sleep(150);
      if (GetForegroundWindow() == h) return true;
    }
    return false;
  }
}
"@
function Ensure-Focus {
  param([IntPtr]$Handle)
  if ($Handle -eq [IntPtr]::Zero) { return $false }
  return [FocusWin]::EnsureFocus($Handle)
}
