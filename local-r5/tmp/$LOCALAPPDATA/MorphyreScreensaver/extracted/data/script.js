// define global vars we want to use here
var time = 0; /// total time passed since R5 start
var timePass = 0;  /// time passed this frame in sec
var sceneLocked = false;
settings.runs = settings.runs+1;

// don't write settings.vis.scene_length back to settings.js as then it's obvious what to change!
var SCENE_TIME = 15;
if (settings.vis.scene_length!=undefined)
	SCENE_TIME = settings.vis.scene_length;

if (settings.favourites==undefined) settings.favourites=[];
// ......................................
/* Now start updating as soon as we've started, if we are NOT a MACOS app...
   MacOS apps just sit there and don't contact servers at all */
if (!(OS=="MACOSX" && APP==="1"))
        restartUpdater();
//......................................
function isFavourite(scene) {
  var i;
  for (i=0;i<settings.favourites.length;i++)
	  if (settings.favourites[i]==scene)
		  return true;
  return false;
}

function addCurrentSceneAsFavourite() {
  if (renderScenes()>0) {
    var scene = renderSceneAt(0);
    if (!isFavourite(scene)) {
      settings.favourites[settings.favourites.length] = scene;
      printOSD("'"+scene+"' added as a favourite");
    } else
      printOSD("'"+scene+"' is already a favourite");
  }
}
//......................................
function setSceneLocked(locked) {
  sceneLocked = locked;
  if (sceneLocked)
    print("scene locked");
  else
    print("scene unlocked");
}
//......................................
// -------------------------------------------------------------------- Event Handlers

function onInit() {
}

function onFrame() {
    time += timePass;
    sceneTime += timePass;

    // check for scenes that want to be removed...
    for (var i=0;i<renderScenes();i++) {
        var scene = renderSceneAt(i);
        var sceneNum = findSceneId(scene);
        if (getSceneInfo(sceneNum, "finished") != 0) {
            print("Scene '"+scene+"' is finished");
            var sceneInputs = getSceneInputs(scene);
            if (sceneInputs == 2) {
                // if it has 2 inputs (fade), we only remove the thing it faded from
                //secondScene = renderSceneAt(i-(1+getTreeSize(renderSceneAt(i-1))));
                removeSceneRecursive(renderSceneAt(i-1));
                renderSceneRemove(scene);
            } else if (sceneInputs == 1) {          
                // If it has one input (announcement/overlay) then we just remove it
                // and leave the rest intact
                renderSceneRemove(scene);
            } else // otherwise we totally remove it and all below it (probably 0 inputs. If >2 it'll break though)
                removeSceneRecursive(scene);

            printRenderList();
            fixSceneTree();
            i = -1; // start the loop again
        }
    }

    // are we waiting for scenes to be loaded?
    if (scenesWaiting) {
      // check to see if we need to do a scene change after things are loaded...
        if (renderScenesInitialised())
          changeToQueuedScene();
    } else if (getScenes() && (((!sceneLocked) && sceneTime>SCENE_TIME) || renderScenes()==0))  {
    	oldSceneCount = renderScenes();
        // if we weren't waiting for a scene, but we timed out or ran out of scenes...
        // have a go at a new scene!
        changeScene(getNewScene(), getNewFade());        
        // if we had no scenes loaded, FORCE it - so we don't get the morphyre logo for too long
        if (oldSceneCount==0)
        	changeToQueuedScene();
        fixSceneTree();
    }
}

function onKill() {

}

function onKeyPress(keyString) {
    print("keyPress '"+keyString+"'");

    if (keyString == "q" || keyString == "escape") {
      print("Exiting...");
      exit();
    }

    var handled = false;

    if (DEBUG_USER) {
      var unhandled = handled;
      handled = true;
      if (keyString == "left") {
        changeScene(getNextScene(-1), getNewFade());
      } else if (keyString == "right") {
        changeScene(getNextScene(1), getNewFade());
      } else if (keyString == "up") {
        changeScene(getNextFullScene(-1), getNewFade());
      } else if (keyString == "down") {
        changeScene(getNextFullScene(1), getNewFade());
      } else if (keyString=="p") {
        screenshot();
      } else if (keyString == "r" || keyString == "R") {
        reloadVisible();
      } else if (keyString=="u" || keyString=="U") {
      	setOverlay("UI", !hasRenderScene("UI"));
      } else handled = unhandled;
    } else {
      /* Don't show the menu as it's annoying when changing track for
       * mac users. */
      if ((keyString == "left") || (keyString == "right"))
        handled = true;
    }

    if (keyString == ".") {
      for (var i=0;i<renderScenes();i++)
        printOSD(i+": "+renderSceneAt(i));
      handled = true;
    }

    if (isRegistered() && !handled) {    	
      var unhandled = handled;
      handled = true;
      if (keyString==" ") changeScene(getNewScene(), getNewFade());
      else if (keyString=="up") changeToPreviousScene();
      else if (keyString=="down") changeScene(getNewScene(),getNewFade());
      else if (keyString=="l" || keyString=="L") setSceneLocked(!sceneLocked);
      else if (keyString=="s" || keyString=="S") setOverlay("Strobe", !hasRenderScene("Strobe"));
      else if (keyString=="h" || keyString=="H") setOverlay("HDR", !hasRenderScene("HDR"));
      else if (keyString=="b" || keyString=="B") setOverlay("Radial Blur", !hasRenderScene("Radial Blur"));
      else if (keyString=="n" || keyString=="N") setOverlay("Negate", !hasRenderScene("Negate"));
      else if (keyString=="1") toggleTheme("heat");
      else if (keyString=="2") toggleTheme("pop");
      else if (keyString=="3") toggleTheme("jazzy");
      else if (keyString=="4") toggleTheme("chilled");
      else if (keyString=="5") toggleTheme("romance");
      else if (keyString=="6") toggleTheme("blackwhite");
      else handled = unhandled;
    }
    if (isRegisteredExtra() && !handled) {    	
      var unhandled = handled;
      handled = true;
      if (keyString=="k" || keyString=="K") setOverlay("Kaleidoscope", !hasRenderScene("Kaleidoscope"));
      else if (keyString=="z" || keyString=="Z") {
    	  addCurrentSceneAsFavourite();
      } else handled = unhandled;
    }

    return handled;
}

function onMouseDown(x, y, button) {
}

function onMouseUp(x, y, button) {
}

function onMouseMove(x, y) {
}

/* Return any info we want to send to the server. */
function getUpdaterInfo() {
  var data = { runs: settings.runs, data: settings.data };
  return JSON.stringify(data, undefined);
}

function onUpdaterDownloaded() {
}
