@echo off

rmdir /s /q db\src\Debug
rmdir /s /q db\src\Release
del /s /q db\*.exe
del /s /q db\*.idb
del /s /q db\*.pdb
del /s /q db\*.map
del db\src\db.vcxproj.user

rmdir /s /q game\src\quest\win32
del /s /q game\src\quest\*.exe
del /s /q game\src\quest\*.idb
del /s /q game\src\quest\*.pdb
del /s /q game\src\quest\*.map
del /s /q game\src\quest\qc.vcxproj.user

rmdir /s /q game\src\Debug
rmdir /s /q game\src\Release
del /s /q game\*.exe
del /s /q game\*.idb
del /s /q game\*.pdb
del /s /q game\*.map
del game\src\game.vcxproj.user

rmdir /s /q libgame\lib
rmdir /s /q libgame\win32
del libgame\libgame.vcxproj.user

rmdir /s /q liblua\lib
rmdir /s /q liblua\win32
del liblua\liblua.vcxproj.user

del /s /q libpoly\*.lib
del /s /q libpoly\*.idb
del /s /q libpoly\*.pdb
del /s /q libpoly\*.map
rmdir /s /q libpoly\win32
del libpoly\libpoly.vcxproj.user

del /s /q libserverkey\*.lib
del /s /q libserverkey\*.idb
del /s /q libserverkey\*.pdb
del /s /q libserverkey\*.map
rmdir /s /q libserverkey\win32
del libserverkey\libserverkey.vcxproj.user

del /s /q libsql\*.lib
del /s /q libsql\*.idb
del /s /q libsql\*.pdb
del /s /q libsql\*.map
rmdir /s /q libsql\win32
del libsql\libsql.vcxproj.user

rmdir /s /q libthecore\lib
rmdir /s /q libthecore\win32
del libthecore\libthecore.vcxproj.user
