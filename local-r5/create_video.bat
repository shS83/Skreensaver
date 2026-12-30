@echo off
rem --------------------------------------------------
rem Use this batch file as follows:
rem    create_video scene_id
rem For instance:
rem    create_video biotunnel2_scene0
rem
rem The video will be saved as output.avi
rem --------------------------------------------------
set width=800
set height=480
set fps=30
set frames=300
set datafile=data.rgba
set scene=%1
set outfile=output.avi
set codec=-ovc lavc -lavcopts vcodec=msmpeg4v2:vbitrate=4000

r5 -screenshots %frames% -fakesound -fps %fps% -size %width% %height% -rawout %datafile% -renderlist "%scene%,Motion Blur"
c:\mplayer\mencoder.exe %datafile% -demuxer rawvideo -rawvideo w=%width%:h=%height%:fps=%fps%:format=rgba %codec% -vf flip -o %outfile%
del %datafile%