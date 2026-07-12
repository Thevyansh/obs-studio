$releaseDir = "c:\Users\thevy\Documents\OBS Design Improvement\build_x64\rundir\Release"
$nsiPath = "c:\Users\thevy\Documents\OBS Design Improvement\installer.nsi"

# Get list of all files in release dir relative to the release dir
$files = Get-ChildItem -Path $releaseDir -Recurse -File
$installCommands = @()
$uninstallCommands = @()

# We group files by directory to use SetOutPath in NSIS
$groups = $files | Group-Object { $_.DirectoryName.Replace($releaseDir, "") }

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
    $relDir = $dir.FullName.Replace($releaseDir, "").TrimStart('\')
    $uninstallCommands += "  RMDir `"`$INSTDIR\$relDir`""
}
$uninstallCommands += "  RMDir `"`$INSTDIR`""

# Convert commands to strings
$installStr = $installCommands -join "`r`n"
$uninstallStr = $uninstallCommands -join "`r`n"

# Write the NSIS template
$nsiTemplate = @"
!include "MUI2.nsh"

Name "OBS Studio Custom"
OutFile "OBS_Studio_Custom_Installer.exe"
InstallDir "`$PROGRAMFILES64\obs-studio-custom"
InstallDirRegKey HKLM "Software\OBS Studio Custom" "Install_Dir"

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

Section "OBS Studio Core" SecCore
  SetRegView 64
  WriteRegStr HKLM "Software\OBS Studio Custom" "Install_Dir" "`$INSTDIR"
  
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBSStudioCustom" "DisplayName" "OBS Studio (Custom Transparent UI)"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBSStudioCustom" "UninstallString" "`$INSTDIR\uninstall.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBSStudioCustom" "DisplayIcon" "`$INSTDIR\bin\64bit\obs64.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBSStudioCustom" "Publisher" "Thevyansh"
  
$installStr

  WriteUninstaller "`$INSTDIR\uninstall.exe"
SectionEnd

Section "Uninstall"
  SetRegView 64
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\OBSStudioCustom"
  DeleteRegKey HKLM "Software\OBS Studio Custom"

$uninstallStr
SectionEnd
"@

$nsiTemplate | Out-File -FilePath $nsiPath -Encoding utf8
