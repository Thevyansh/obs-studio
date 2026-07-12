$releaseDir = "c:\Users\thevy\Documents\OBS Design Improvement\build_x64\rundir\Release"
$nsiPath = "c:\Users\thevy\Documents\OBS Design Improvement\installer.nsi"

# Get list of all files in release dir relative to the release dir
$files = Get-ChildItem -Path $releaseDir -Recurse -File
$installCommands = @()
$uninstallCommands = @()

# We group files by directory to use SetOutPath in NSIS
$groups = $files | Group-Object { $_.DirectoryName.Substring($releaseDir.Length) }

foreach ($group in $groups) {
    $relDir = $group.Name.TrimStart('\')
    if ($relDir -eq "") {
        $installCommands += "  SetOutPath `"`$INSTDIR`""
    } else {
        $installCommands += "  SetOutPath `"`$INSTDIR\$relDir`""
    }
    
    foreach ($file in $group.Group) {
        $filename = $file.Name
        $fullPath = $file.FullName
        $installCommands += "  File `"$fullPath`""
        
        if ($relDir -eq "") {
            $uninstallCommands += "  Delete `"`$INSTDIR\$filename`""
        } else {
            $uninstallCommands += "  Delete `"`$INSTDIR\$relDir\$filename`""
        }
    }
}

# Add uninstaller delete command
$uninstallCommands += "  Delete `"`$INSTDIR\uninstall.exe`""

# Now we also want to remove empty folders (in reverse order of depth)
$dirs = Get-ChildItem -Path $releaseDir -Recurse -Directory | Sort-Object { $_.FullName.Length } -Descending
foreach ($dir in $dirs) {
    $relDir = $dir.FullName.Substring($releaseDir.Length).TrimStart('\')
    $uninstallCommands += "  RMDir `"`$INSTDIR\$relDir`""
}
$uninstallCommands += "  RMDir `"`$INSTDIR`""

# Convert commands to strings
$installStr = $installCommands -join "`r`n"
$uninstallStr = $uninstallCommands -join "`r`n"

# Write the NSIS template
$nsiTemplate = @"
!include "MUI2.nsh"

Name "OBS Studio"
OutFile "OBS_Studio_Installer.exe"
InstallDir "`$PROGRAMFILES64\obs-studio"
InstallDirRegKey HKLM "Software\OBS Studio" "Install_Dir"

RequestExecutionLevel admin

!define MUI_ABORTWARNING
!define MUI_ICON "c:\Users\thevy\Documents\OBS Design Improvement\frontend\cmake\windows\obs-studio.ico"
!define MUI_UNICON "c:\Users\thevy\Documents\OBS Design Improvement\frontend\cmake\windows\obs-studio.ico"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_WELCOME
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH

!insertmacro MUI_LANGUAGE "English"

Function .onInit
  SetRegView 64
  # Try to read default installation dir from 64-bit registry
  ReadRegStr `$0 HKLM "Software\OBS Studio" "Install_Dir"
  StrCmp `$0 "" no_reg
    StrCpy `$INSTDIR `$0
  no_reg:
FunctionEnd

Function un.onInit
  SetRegView 64
FunctionEnd

Section "OBS Studio Core" SecCore
  SetRegView 64
  WriteRegStr HKLM "Software\OBS Studio" "Install_Dir" "`$INSTDIR"
  
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBS-Studio" "DisplayName" "OBS Studio"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBS-Studio" "UninstallString" "`$INSTDIR\uninstall.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBS-Studio" "DisplayIcon" "`$INSTDIR\bin\64bit\obs64.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBS-Studio" "Publisher" "OBS Project"
  
$installStr

  WriteUninstaller "`$INSTDIR\uninstall.exe"
SectionEnd

Section "Uninstall"
  SetRegView 64
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBS-Studio"
  DeleteRegKey HKLM "Software\OBS Studio"

$uninstallStr
SectionEnd
"@

$nsiTemplate | Out-File -FilePath $nsiPath -Encoding utf8
