Option Explicit
Dim fs, shell, root, text, expression, matches, exeName, arch, args, i, exePath
Set fs = CreateObject("Scripting.FileSystemObject")
Set shell = CreateObject("WScript.Shell")
root = fs.GetParentFolderName(WScript.ScriptFullName)
On Error Resume Next
text = fs.OpenTextFile(fs.BuildPath(root, "project.json"), 1).ReadAll
If Err.Number <> 0 Then
    MsgBox "Missing project.json next to the launcher.", 16, "Game launcher"
    WScript.Quit 1
End If
On Error GoTo 0
Set expression = New RegExp
expression.Pattern = """executable""\s*:\s*""([A-Za-z0-9_.-]+\.exe)"""
expression.IgnoreCase = True
Set matches = expression.Execute(text)
If matches.Count <> 1 Then
    MsgBox "Invalid executable in project.json.", 16, "Game launcher"
    WScript.Quit 1
End If
exeName = matches(0).SubMatches(0)
arch = "x64"
args = ""
i = 0
Do While i < WScript.Arguments.Count
    If WScript.Arguments(i) = "--arch" Then
        i = i + 1
        If i >= WScript.Arguments.Count Then
            MsgBox "Usage: run_windows.vbs [--arch x86|x64] [game arguments]", 16, "Game launcher"
            WScript.Quit 1
        End If
        arch = WScript.Arguments(i)
        If arch <> "x86" And arch <> "x64" Then
            MsgBox "Architecture must be x86 or x64.", 16, "Game launcher"
            WScript.Quit 1
        End If
    Else
        args = args & " " & QuoteArg(WScript.Arguments(i))
    End If
    i = i + 1
Loop
exePath = fs.BuildPath(root, "build\windows-" & arch & "-release\" & exeName)
If Not fs.FileExists(exePath) Then
    MsgBox "Build missing. Run build.bat --target windows-" & arch & " first.", 16, "Game launcher"
    WScript.Quit 1
End If
shell.CurrentDirectory = fs.GetParentFolderName(exePath)
shell.Run QuoteArg(exePath) & args, 1, False

Function QuoteArg(value)
    Dim result, slashes, position, character
    result = """"
    slashes = 0
    For position = 1 To Len(value)
        character = Mid(value, position, 1)
        If character = "\" Then
            slashes = slashes + 1
        Else
            If character = """" Then
                result = result & String(slashes * 2 + 1, "\") & """"
            Else
                result = result & String(slashes, "\") & character
            End If
            slashes = 0
        End If
    Next
    QuoteArg = result & String(slashes * 2, "\") & """"
End Function
