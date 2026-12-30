@echo off
rem This Batch file uses R5Utils to recalculate all the XML Files
rem for scenes. You can then change ColourSchemes.xml and SceneInfo.xml
rem in order to add hundreds of your own scenes...
echo Recalculating Scene XML files and template XML 
echo from scenes/build/ColourSchemes.xml and scenes/build/SceneInfo.xml...
jre\bin\java.exe -cp R5Utils.jar SceneXmlCreator 
