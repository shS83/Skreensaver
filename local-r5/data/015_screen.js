
function dumpScreens() {
    var screens = 0;
    var rect = getMonitorPosition(screens);
    while (rect != undefined) {
      print("SCREEN["+screens+"]: "+JSON.stringify(rect,undefined));
      screens++;
      rect = getMonitorPosition(screens);
    }
    print("ALL["+screens+"]: "+JSON.stringify(getMonitorPosition(-1),undefined));
}

/** Get array of all screens */
function getScreenArray() {
    var screens = 0;
    var rect = getMonitorPosition(screens);
    var screenArray = [];
    while (rect != undefined) {
      rect.selected = 0;
      if (settings.window.screens != undefined)
        rect.selected = settings.window.screens.contains(screens);
      screenArray[screens] = rect;
      screens++;
      rect = getMonitorPosition(screens);
    }
    return screenArray;
}

function calculateWindowSize() {
    settings.window.fullscreen = 0;
    settings.window.left = 20;
    settings.window.top = 20;
    settings.window.width = 640;
    settings.window.height = 480;
    /* if the screens array is defined, find the rectangle that surrounds
       all the screens */
    if (settings.window.screens != undefined) {
      var screens = settings.window.screens;
      print("Using screens "+JSON.stringify(screens, undefined));
      var first = true;
      for (i=0;i<screens.length;i++) {
        var screen = screens[i];
        var rect = getMonitorPosition(screen); 
        if (rect != undefined) {
          print("Screen settings defined");
          if (first) {
              settings.window.left = rect.x;
              settings.window.top = rect.y;
              settings.window.width = rect.width;
              settings.window.height = rect.height;
              settings.window.fullscreen = 1;
              first = false;
          } else {
              // find the rect containing all these screens
              if (rect.x<settings.window.left) settings.window.left = rect.x;
              if (rect.y<settings.window.top) settings.window.top = rect.y;
              if (rect.x+rect.width>settings.window.left+settings.window.width) 
                  settings.window.width = (rect.x+rect.width) - settings.window.left;
              if (rect.y+rect.height>settings.window.top+settings.window.height) 
                  settings.window.height = (rect.y+rect.height) - settings.window.top;
          }
        } else {
          print("Screen "+screen+" requested, but not able to get bounds.");
        }
      }
    }
    if (settings.window.fullscreen)
      print("FULLSCREEN "+settings.window.left+","+settings.window.top+" "+settings.window.width+"x"+settings.window.height);
    else
      print("WINDOW "+settings.window.left+","+settings.window.top+" "+settings.window.width+"x"+settings.window.height);
}

/** Update the window with the settings we calculated */
function updateWindowSize() {
    var s = settings.window;
    setWindowPosition(s.left, s.top, s.width, s.height, !s.fullscreen);
}

// dump all screens
//dumpScreens();
calculateWindowSize();
// we do this before the window is created, so no need to update the window with updateWindowSize
