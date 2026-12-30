/** Utils common between free, personal and pro */
setTweak(316, 0.05); // default stereo separation

var sceneTime = 0; // the time this scene has been on for
var scenesWaiting = false; /// Are scenes waiting to be loaded?
var waitingScene = ""; /// If they are, this is what they are...
var waitingFade = "";  /// If they are, this is what they are...

var theme_string = ""; // What are the currently selected themes?
var sceneHistory = []; // A history of the scenes we've just played...


function hasTheme(theme) {
	return theme_string.split(",").contains(theme);
}

function addTheme(theme) {
	var themes = theme_string.split(",");
	if (!themes.contains(theme)) {
		themes[themes.length]=theme;
	}
	theme_string = themes.join(",");
	print("add "+theme+" => "+theme_string);
}

function removeTheme(theme) {
	var themes = theme_string.split(",");
	themes.remove(theme);
	theme_string = themes.join(",");
	print("remove "+theme+" => "+theme_string);
}

function toggleTheme(theme) {
	if (hasTheme(theme))
                removeTheme(theme);
        else
                addTheme(theme);
}


function printRenderList() {
    print("RENDERLIST BEGIN");
    for (var i=0;i<renderScenes();i++)
        print(i+": "+renderSceneAt(i));
    print("RENDERLIST END");
}

function hasRenderScene(id) {
    for (var i=0;i<renderScenes();i++)
        if (id == renderSceneAt(i))
        	return true;
    return false;
}

function forceChangeScene(newScene, newFade) {
    if (newScene != "") {
        if ((newFade != "") && (renderScenes()>0)) {
            var head = renderScenes();
            var sceneType = getSceneInfo(findSceneId(renderSceneAt(head-1)), "Type");
            while ((sceneType == "overlay") || (sceneType == "announce")) {
              head--;
              sceneType = getSceneInfo(findSceneId(renderSceneAt(head-1)), "Type");
            }
            if (head == renderScenes())
              head = -1;

            renderSceneInsert(newFade, head);
            renderSceneInsert(newScene, 0);
        } else {
            // fixme
            renderSceneRemoveAll();
            renderSceneInsert(newScene, -1);
        }
        fixSceneTree();
    }
    sceneTime = 0;
}

function changeToQueuedScene() {
  print("changeToQueuedScene()");
  forceChangeScene(waitingScene, waitingFade);
  scenesWaiting = false;
  waitingScene = "";
  waitingFade = "";
  if (newScene != "")
    printRenderList();
}

function changeScene(newScene, newFade) {
  if (!scenesWaiting) {
    print("ChangeScene('"+newScene+"', '"+newFade+"')");
    if (hasRenderScene(newScene)) {
    	print("We already have "+newScene+" in renderlist - ignoring");
    	return;
    }
    if (newScene!="") {
    	renderSceneInitialise(newScene);
    	if (sceneHistory.length>10)
    		sceneHistory.remove(sceneHistory[0]);
    	sceneHistory[sceneHistory.length] = newScene;
    }
    if (newFade!="") renderSceneInitialise(newFade);
    scenesWaiting = true;
    waitingScene = newScene;
    waitingFade = newFade;
    sceneTime = 0;
  }
}

function changeToPreviousScene() {
    print("changeToPreviousScene()");
    
    if (sceneHistory.length>0) {
    	// remove the scene we're currently on
    	sceneHistory.remove(sceneHistory[sceneHistory.length-1]);
    	/* change to last scene. we could have had 2 scenes the same
    	 * so check again for length (rather than a >=2 check at start) */
        if (sceneHistory.length>0) {
          var prevScene = sceneHistory[sceneHistory.length-1];
          sceneHistory.remove(prevScene);
    	  changeScene(prevScene, getNewFade());
        }
    }
}

function getSceneInputs(sceneId) {
    var sceneNum = findSceneId(sceneId);
    if (getSceneInfo(sceneNum, "Inputs") != "")
        return Integer.parseInt(getSceneInfo(sceneNum, "Inputs"));
    var sceneType = getSceneInfo(sceneNum, "Type");
    if (sceneType == "fade")
        return 2;
    if (sceneType == "overlay")
        return 1;
    if (sceneType == "announce")
        return 1;
    return 0;
}

/// Given a Scene's index in the renderList, find out how many other scenes it depends on (as we have a tree...). Will return 1 if none
function getTreeSize(sceneIdx) {
    if (sceneIdx<0) {
      print("ERROR getTreeSize failed");
      printRenderList();
      return 0;
    }
    var inputs = getSceneInputs(renderSceneAt(sceneIdx));
    var count = 1;
    for (var i=0;i<inputs;i++) 
        count = count + getTreeSize(sceneIdx-count);

    return count;
}

/// Fix up the scene tree, this could have got broken because Morphrye refused to duplicate a scene...
function fixSceneTree() {
    var realSize = renderScenes();
    var treeSize = getTreeSize(realSize-1);
    if (treeSize < realSize) {
        print("Too many scenes in the renderList ("+realSize+" vs "+treeSize+"). fixing up");
        var toRemove = realSize - treeSize;
        for (i=0;i<toRemove;i++)
                renderSceneRemove(renderSceneAt(0));
    }
}

function removeSceneRecursive(sceneId) {
    var inputs = getSceneInputs(sceneId);
    // remove all inputs (the scene just before)
    for (var i=0;i<inputs;i++)
        removeSceneRecursive(renderSceneAt(renderSceneFind(sceneId)-1));
    // remove this scene
    renderSceneRemove(sceneId);
}

function isSceneUsable(sceneId) {
    var sceneNum = findSceneId(sceneId);
    return (getSceneInfo(sceneNum, "Type") == "scene") &&
           renderSceneFind(sceneId)==-1; // not currently rendering
}

function isFadeUsable(fadeId) {
    var fadeNum = findSceneId(fadeId);
    return (getSceneInfo(fadeNum, "Type") == "fade") &&
           renderSceneFind(fadeId)==-1; // not currently rendering
}

/// Return the ID of a new scene
function getNewScene() {
    var newScene = getRandomScene("scene", theme_string);
    var tries = 10;
    while ((tries>0) && !isSceneUsable(newScene)) {
        newScene = getRandomScene("scene", theme_string);
        tries--;
    }
    if (tries==0)
       return "";
    return newScene;
}

/// Return the ID of a new fade
function getNewFade() {
    var newFade = getRandomScene("fade", "");
    var tries = 10;
    while ((tries>0) && !isFadeUsable(newFade)) {
      newFade = getRandomScene("fade", "");
      tries--;
    }
    if (tries==0)
       return "";
    return newFade;
}

/// Search in the given direction for the next scene - direction is either 1 or -1
function getNextScene(direction) {
    var tries = 100;
    var currentSceneNum = 0;
    if (renderScenes()>0)
        currentSceneNum = findSceneId(renderSceneAt(0));
    var nextSceneNum = currentSceneNum; // first try should always be non-usable
    while ((tries>0) && !isSceneUsable(getSceneInfo(nextSceneNum, "id"))) {
        nextSceneNum += direction;
        if (nextSceneNum >= getScenes())
            nextSceneNum -= getScenes();
        if (nextSceneNum < 0)
            nextSceneNum += getScenes();
        tries--;
    }
    if (tries>0)
       return getSceneInfo(nextSceneNum, "id");
    else
       return "";
}

/* Search in the given direction for the next scene of a totally different
 * scene ID - direction is either 1 or -1 */
function getNextFullScene(direction) {
    var tries = 500;
    var currentSceneNum = 0;
    if (renderScenes()>0)
        currentSceneNum = findSceneId(renderSceneAt(0));
    var origSceneId = getSceneInfo(currentSceneNum, "SceneId");
    var nextSceneNum = currentSceneNum; // first try should always be non-usable
    while ((tries>0) && (!isSceneUsable(getSceneInfo(nextSceneNum, "id")) ||
                         getSceneInfo(nextSceneNum, "SceneId")==origSceneId)) {
        nextSceneNum += direction;
        if (nextSceneNum >= getScenes())
            nextSceneNum -= getScenes();
        if (nextSceneNum < 0)
            nextSceneNum += getScenes();
        tries--;
    }
    if (tries>0)
       return getSceneInfo(nextSceneNum, "id");
    else
       return "";
}

function setOverlay(overlay_id, overlay_on) {
  // return if we are already in the correct state
  if (overlay_on == hasRenderScene(overlay_id))
    return;

  if (overlay_on) {
	// add it...
    renderSceneInsert(overlay_id, renderScenes());
  } else {
    // remove it. If it has the 'HasFadeOut' Data element then we
    // ask it nicely - otherwise we just kill it 
    if (getSceneInfo(findSceneId(overlay_id),"HasFadeOut")=="1")
      renderSceneSet(renderSceneFind(overlay_id),"FadeOut","1");
    else
      renderSceneRemove(overlay_id);  
  }
}

