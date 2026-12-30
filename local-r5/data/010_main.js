// define global vars we want to use here
var time = 0; /// total time passed since R5 start
var timePass = 0;  /// time passed this frame in sec
var sceneLocked = false;

SCENE_TIME = 10;
sceneLocked = true;
// ......................................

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
        print("changing");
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
    // look in settings.keys for binding...
	if (settings.keys[keyString]!=undefined) {
		settings.keys[keyString]();
		return;
	}
    
    if (keyString == "q" || keyString == "escape") {
      print("Exiting...");
      exit();
    }

    var handled = true;
    if (keyString == "left") {
      changeScene(getNextScene(-1), getNewFade());
    } else if (keyString == "right") {
      changeScene(getNextScene(1), getNewFade());
    } else if (keyString == "up") {
      changeScene(getNextFullScene(-1), getNewFade());
    } else if (keyString == "down") {
      changeScene(getNextFullScene(1), getNewFade());
    } else if (keyString == ".") {
      for (var i=0;i<renderScenes();i++)
        printOSD(i+": "+renderSceneAt(i));
    } else if (keyString=="p") {
      screenshot();
    } else if (keyString == "r" || keyString == "R") {
      reloadVisible();
    } else if (keyString == "s" || keyString == "S") {
      screenshot();
    } else if (keyString=="b" || keyString=="B") {
      setOverlay("Radial Blur", !hasRenderScene("Radial Blur"));
    } else handled = false;
}

function onMouseDown(x, y, button) {
}

function onMouseUp(x, y, button) {
}

function onMouseMove(x, y) {
}

/* Return any info we want to send to the server. */
function getUpdaterInfo() {
  return "none";
}

function onUpdaterDownloaded() {
}
