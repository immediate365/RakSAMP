@echo off
setlocal

echo [BUILD] RakSAMPClient (VS2022 BuildTools)
echo.

:: VS2022 BuildTools environment
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x86
if errorlevel 1 (
    echo [ERROR] Failed to set up VS2022 BuildTools environment
    exit /b 1
)

set SRCDIR=%~dp0client\src
set RAKDIR=%~dp0raknet
set SAMPDIR=%~dp0raknet\SAMP
set TINYDIR=%~dp0tinyxml
set COMMONDIR=%~dp0common
set OUTDIR=%~dp0bin
set OBJDIR=%~dp0obj

if not exist "%OUTDIR%" mkdir "%OUTDIR%"
if not exist "%OBJDIR%" mkdir "%OBJDIR%"
del /q "%OBJDIR%\*.obj" "%OBJDIR%\*.res" 2>nul

set INCLUDES=/I"%SRCDIR%" /I"%RAKDIR%" /I"%SAMPDIR%" /I"%COMMONDIR%" /I"%TINYDIR%"
set DEFINES=/DWIN32 /DNDEBUG /D_CONSOLE /D_CRT_SECURE_NO_WARNINGS /D_CRT_SECURE_NO_DEPRECATE /DRAKSAMP_CLIENT /DWINDOWS_IGNORE_PACKING_MISMATCH
set CFLAGS=/nologo /O2 /Ot /Oy /EHsc /MT /Zp1 /GS- /Gy /W3 %INCLUDES% %DEFINES%

echo [BUILD] Compiling client sources...

:: Client source files
cl %CFLAGS% /c /Fo"%OBJDIR%\main.obj"         "%SRCDIR%\main.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\netgame.obj"      "%SRCDIR%\netgame.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\netrpc.obj"       "%SRCDIR%\netrpc.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\localplayer.obj"  "%SRCDIR%\localplayer.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\misc_funcs.obj"   "%SRCDIR%\misc_funcs.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\math_stuff.obj"   "%SRCDIR%\math_stuff.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\cmds.obj"         "%SRCDIR%\cmds.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\console.obj"      "%SRCDIR%\console.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\window.obj"       "%SRCDIR%\window.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\xmlsets.obj"      "%SRCDIR%\xmlsets.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\rcon.obj"         "%SRCDIR%\rcon.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\dialog.obj"       "%SRCDIR%\dialog.cpp"

echo [BUILD] Compiling RakNet sources...

:: RakNet source files
cl %CFLAGS% /c /Fo"%OBJDIR%\_findfirst.obj"           "%RAKDIR%\_findfirst.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\AsynchronousFileIO.obj"   "%RAKDIR%\AsynchronousFileIO.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\BitStream.obj"            "%RAKDIR%\BitStream.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\BitStream_NoTemplate.obj" "%RAKDIR%\BitStream_NoTemplate.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\CheckSum.obj"             "%RAKDIR%\CheckSum.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\DataBlockEncryptor.obj"   "%RAKDIR%\DataBlockEncryptor.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\DataCompressor.obj"       "%RAKDIR%\DataCompressor.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\DS_ByteQueue.obj"         "%RAKDIR%\DS_ByteQueue.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\DS_HuffmanEncodingTree.obj" "%RAKDIR%\DS_HuffmanEncodingTree.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\DS_Table.obj"             "%RAKDIR%\DS_Table.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\EncodeClassName.obj"      "%RAKDIR%\EncodeClassName.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\GetTime.obj"              "%RAKDIR%\GetTime.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\InternalPacketPool.obj"   "%RAKDIR%\InternalPacketPool.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\LinuxStrings.obj"         "%RAKDIR%\LinuxStrings.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\NetworkIDGenerator.obj"   "%RAKDIR%\NetworkIDGenerator.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\NetworkTypes.obj"         "%RAKDIR%\NetworkTypes.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\PluginInterface.obj"      "%RAKDIR%\PluginInterface.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\RakClient.obj"            "%RAKDIR%\RakClient.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\RakNetStatistics.obj"     "%RAKDIR%\RakNetStatistics.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\RakNetworkFactory.obj"    "%RAKDIR%\RakNetworkFactory.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\RakPeer.obj"              "%RAKDIR%\RakPeer.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\rakserver.obj"            "%RAKDIR%\rakserver.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\RakSleep.obj"             "%RAKDIR%\RakSleep.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\Rand.obj"                 "%RAKDIR%\Rand.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\ReliabilityLayer.obj"     "%RAKDIR%\ReliabilityLayer.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\rijndael.obj"             "%RAKDIR%\rijndael.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\RPCMap.obj"               "%RAKDIR%\RPCMap.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\SHA1.obj"                 "%RAKDIR%\SHA1.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\SimpleMutex.obj"          "%RAKDIR%\SimpleMutex.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\SocketLayer.obj"          "%RAKDIR%\SocketLayer.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\StringCompressor.obj"     "%RAKDIR%\StringCompressor.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\StringTable.obj"          "%RAKDIR%\StringTable.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\SystemAddressList.obj"    "%RAKDIR%\SystemAddressList.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\TableSerializer.obj"      "%RAKDIR%\TableSerializer.cpp"

echo [BUILD] Compiling SAMP protocol sources...

:: SAMP protocol sources
cl %CFLAGS% /c /Fo"%OBJDIR%\samp_auth.obj"    "%SAMPDIR%\samp_auth.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\samp_netencr.obj" "%SAMPDIR%\samp_netencr.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\SAMPRPC.obj"      "%SAMPDIR%\SAMPRPC.cpp"

echo [BUILD] Compiling TinyXML sources...

:: TinyXML sources
cl %CFLAGS% /c /Fo"%OBJDIR%\tinystr.obj"        "%TINYDIR%\tinystr.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\tinyxml.obj"        "%TINYDIR%\tinyxml.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\tinyxmlerror.obj"   "%TINYDIR%\tinyxmlerror.cpp"
cl %CFLAGS% /c /Fo"%OBJDIR%\tinyxmlparser.obj"  "%TINYDIR%\tinyxmlparser.cpp"

echo [BUILD] Compiling common sources...

:: Common sources
cl %CFLAGS% /c /Fo"%OBJDIR%\common.obj"  "%COMMONDIR%\common.cpp"

echo [BUILD] Compiling resource...

:: Resource file
rc /nologo /fo"%OBJDIR%\RakSAMPClient.res" "%SRCDIR%\RakSAMPClient.rc"

echo [BUILD] Linking...

:: Link everything
link /nologo /OUT:"%OUTDIR%\RakSAMPClient.exe" /SUBSYSTEM:WINDOWS /INCREMENTAL:NO /OPT:REF /OPT:ICF /DYNAMICBASE /NXCOMPAT:NO /MACHINE:X86 ^
    "%OBJDIR%\main.obj" ^
    "%OBJDIR%\netgame.obj" ^
    "%OBJDIR%\netrpc.obj" ^
    "%OBJDIR%\localplayer.obj" ^
    "%OBJDIR%\misc_funcs.obj" ^
    "%OBJDIR%\math_stuff.obj" ^
    "%OBJDIR%\cmds.obj" ^
    "%OBJDIR%\console.obj" ^
    "%OBJDIR%\window.obj" ^
    "%OBJDIR%\xmlsets.obj" ^
    "%OBJDIR%\rcon.obj" ^
    "%OBJDIR%\dialog.obj" ^
    "%OBJDIR%\_findfirst.obj" ^
    "%OBJDIR%\AsynchronousFileIO.obj" ^
    "%OBJDIR%\BitStream.obj" ^
    "%OBJDIR%\BitStream_NoTemplate.obj" ^
    "%OBJDIR%\CheckSum.obj" ^
    "%OBJDIR%\DataBlockEncryptor.obj" ^
    "%OBJDIR%\DataCompressor.obj" ^
    "%OBJDIR%\DS_ByteQueue.obj" ^
    "%OBJDIR%\DS_HuffmanEncodingTree.obj" ^
    "%OBJDIR%\DS_Table.obj" ^
    "%OBJDIR%\EncodeClassName.obj" ^
    "%OBJDIR%\GetTime.obj" ^
    "%OBJDIR%\InternalPacketPool.obj" ^
    "%OBJDIR%\LinuxStrings.obj" ^
    "%OBJDIR%\NetworkIDGenerator.obj" ^
    "%OBJDIR%\NetworkTypes.obj" ^
    "%OBJDIR%\PluginInterface.obj" ^
    "%OBJDIR%\RakClient.obj" ^
    "%OBJDIR%\RakNetStatistics.obj" ^
    "%OBJDIR%\RakNetworkFactory.obj" ^
    "%OBJDIR%\RakPeer.obj" ^
    "%OBJDIR%\rakserver.obj" ^
    "%OBJDIR%\RakSleep.obj" ^
    "%OBJDIR%\Rand.obj" ^
    "%OBJDIR%\ReliabilityLayer.obj" ^
    "%OBJDIR%\rijndael.obj" ^
    "%OBJDIR%\RPCMap.obj" ^
    "%OBJDIR%\SHA1.obj" ^
    "%OBJDIR%\SimpleMutex.obj" ^
    "%OBJDIR%\SocketLayer.obj" ^
    "%OBJDIR%\StringCompressor.obj" ^
    "%OBJDIR%\StringTable.obj" ^
    "%OBJDIR%\SystemAddressList.obj" ^
    "%OBJDIR%\TableSerializer.obj" ^
    "%OBJDIR%\samp_auth.obj" ^
    "%OBJDIR%\samp_netencr.obj" ^
    "%OBJDIR%\SAMPRPC.obj" ^
    "%OBJDIR%\tinystr.obj" ^
    "%OBJDIR%\tinyxml.obj" ^
    "%OBJDIR%\tinyxmlerror.obj" ^
    "%OBJDIR%\tinyxmlparser.obj" ^
    "%OBJDIR%\common.obj" ^
    "%OBJDIR%\RakSAMPClient.res" ^
    ws2_32.lib comctl32.lib kernel32.lib user32.lib gdi32.lib

if errorlevel 1 (
    echo.
    echo [ERROR] Link failed
    exit /b 1
)

echo.
echo [BUILD] Success: %OUTDIR%\RakSAMPClient.exe
dir "%OUTDIR%\RakSAMPClient.exe"
