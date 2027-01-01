@echo off

rmdir /s /q CRootLib\Debug
rmdir /s /q CRootLib\Cython
rmdir /s /q CRootLib\Distribute
rmdir /s /q CRootLib\Release
del CRootLib\CRootLib.vcxproj.user
del CRootLib\RootLib\*.py
del CRootLib\RootLib\cyTemp\*.c
del CRootLib\RootLib\cyTemp\*.py

rmdir /s /q CWebBrowser\Debug
rmdir /s /q CWebBrowser\Cython
rmdir /s /q CWebBrowser\Distribute
rmdir /s /q CWebBrowser\Release
del CWebBrowser\CWebBrowser.vcxproj.user

rmdir /s /q EffectLib\Debug
rmdir /s /q EffectLib\Cython
rmdir /s /q EffectLib\Distribute
rmdir /s /q EffectLib\Release
del EffectLib\EffectLib.vcxproj.user

rmdir /s /q EterBase\Debug
rmdir /s /q EterBase\Cython
rmdir /s /q EterBase\Distribute
rmdir /s /q EterBase\Release
del EterBase\EterBase.vcxproj.user

rmdir /s /q EterGrnLib\Debug
rmdir /s /q EterGrnLib\Cython
rmdir /s /q EterGrnLib\Distribute
rmdir /s /q EterGrnLib\Release
del EterGrnLib\EterGrnLib.vcxproj.user

rmdir /s /q EterImageLib\Debug
rmdir /s /q EterImageLib\Cython
rmdir /s /q EterImageLib\Distribute
rmdir /s /q EterImageLib\Release
del EterImageLib\EterImageLib.vcxproj.user

rmdir /s /q EterLib\Debug
rmdir /s /q EterLib\Cython
rmdir /s /q EterLib\Distribute
rmdir /s /q EterLib\Release
del EterLib\EterLib.vcxproj.user

rmdir /s /q EterLocale\Debug
rmdir /s /q EterLocale\Cython
rmdir /s /q EterLocale\Distribute
rmdir /s /q EterLocale\Release
del EterLocale\EterLocale.vcxproj.user

rmdir /s /q EterPack\Debug
rmdir /s /q EterPack\Cython
rmdir /s /q EterPack\Distribute
rmdir /s /q EterPack\Release
del EterPack\EterPack.vcxproj.user

rmdir /s /q EterPythonLib\Debug
rmdir /s /q EterPythonLib\Cython
rmdir /s /q EterPythonLib\Distribute
rmdir /s /q EterPythonLib\Release
del EterPythonLib\EterPythonLib.vcxproj.user

rmdir /s /q GameLib\Debug
rmdir /s /q GameLib\Cython
rmdir /s /q GameLib\Distribute
rmdir /s /q GameLib\Release
del GameLib\GameLib.vcxproj.user

rmdir /s /q MilesLib\Debug
rmdir /s /q MilesLib\Cython
rmdir /s /q MilesLib\Distribute
rmdir /s /q MilesLib\Release
del MilesLib\MilesLib.vcxproj.user

rmdir /s /q PRTerrainLib\Debug
rmdir /s /q PRTerrainLib\Cython
rmdir /s /q PRTerrainLib\Distribute
rmdir /s /q PRTerrainLib\Release
del PRTerrainLib\PRTerrainLib.vcxproj.user

rmdir /s /q ScriptLib\Debug
rmdir /s /q ScriptLib\Cython
rmdir /s /q ScriptLib\Distribute
rmdir /s /q ScriptLib\Release
del ScriptLib\ScriptLib.vcxproj.user

rmdir /s /q SpeedTreeLib\Debug
rmdir /s /q SpeedTreeLib\Cython
rmdir /s /q SpeedTreeLib\Distribute
rmdir /s /q SpeedTreeLib\Release
del SpeedTreeLib\SpeedTreeLib.vcxproj.user

rmdir /s /q SphereLib\Debug
rmdir /s /q SphereLib\Cython
rmdir /s /q SphereLib\Distribute
rmdir /s /q SphereLib\Release
del SphereLib\SphereLib.vcxproj.user

rmdir /s /q UserInterface\Debug
rmdir /s /q UserInterface\Cython
rmdir /s /q UserInterface\Distribute
rmdir /s /q UserInterface\Release
del UserInterface\UserInterface.vcxproj.user
