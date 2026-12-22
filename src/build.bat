@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
set O=..\build\release
set OUT=..\build\dsound.dll
set DEF=
if not exist ..\build mkdir ..\build
if not exist %O% mkdir %O%
set MH=minhook\src\buffer.c minhook\src\hook.c minhook\src\trampoline.c minhook\src\hde\hde32.c
if exist rkjp.rc (rc /nologo /fo %O%\rkjp.res rkjp.rc || exit /b 1) else (echo. > nul)
set RES=
if exist %O%\rkjp.res set RES=%O%\rkjp.res
cl /nologo /O2 /MT /W3 /utf-8 /LD /D_CRT_SECURE_NO_WARNINGS %DEF% /Fo%O%\ proxy.c rkjp.c text.c subs.c movie.c image.c %MH% %RES% /Fe%OUT% /link /DEF:dsound.def kernel32.lib user32.lib gdi32.lib advapi32.lib ole32.lib || exit /b 1
