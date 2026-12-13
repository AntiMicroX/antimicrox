# Troubleshooting Windows startup

If **Launch At Windows Startup** is enabled but no window appears after you sign in, check Task Manager for `antimicrox.exe`. With **Launch In Tray** enabled, the program can already be running in the notification area.

If there is no process, open `shell:startup` in File Explorer and check whether the AntiMicroX shortcut exists and points to the installed executable. In 3.6.2, saving Settings again can remove the shortcut ([#870](https://github.com/AntiMicroX/antimicrox/issues/870)). To manage startup yourself, turn off the in-app startup option, save Settings, and put your own shortcut in that folder under a different name, such as `AntiMicroX at logon.lnk`.

If the shortcut works manually but asks for elevation, check **Properties → Compatibility → Run this program as an administrator** on `antimicrox.exe`, including **Change settings for all users**. Windows can skip Startup entries that require elevation. If you only need ordinary user privileges, clear that setting and test the shortcut again.

If you want to keep the compatibility setting for manual launches, you can run just the sign-in instance with ordinary privileges. On systems with Windows Script Host and VBScript enabled:

1. Save the following as `start-antimicrox.vbs` outside the Startup folder. Replace the example path with the full path to your installed executable.

   ```vbscript
   Set shell = CreateObject("WScript.Shell")
   shell.Environment("Process").Item("__COMPAT_LAYER") = "RunAsInvoker"
   shell.Run """C:\Program Files\AntiMicroX\bin\antimicrox.exe""", 1, False
   ```

2. Point your own Startup shortcut at `wscript.exe` followed by the quoted full path to the script. Exit AntiMicroX from the tray, run the shortcut, and check Task Manager. Then sign out and back in to verify startup.

This instance runs at the same privilege level as the signed-in desktop. Games running as administrator may not receive its mapped input. To undo the workaround, remove your shortcut and script.
