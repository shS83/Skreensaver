/* Morphyre file for Morphyre Devices */

var UPDATE_TIME = 5*60; // 5 minutes
var updateTime = UPDATE_TIME+1; // Time until we update again (force at start!)

// define global vars we want to use here
var time = 0; /// total time passed since R5 start
var timePass = 0;  /// time passed this frame in sec
var sceneLocked = false;
var currentPlaylistItemIdx = -1;
var currentPlaylistItem = { insequence : true };
var isFirstFrame = true;
// safety stuff
if (settings.playlist === undefined) settings.playlist = {};
if (settings.playlist.scenes === undefined) settings.playlist.scenes = [];
if (settings.theme_string !== undefined) theme_string = settings.theme_string;
// ......................................

function setSceneLocked(locked) {
  sceneLocked = locked;
  if (sceneLocked)
    print("scene locked");
  else
    print("scene unlocked");
}

// work out what to do next from the playlist
function getNextPlaylistItem() {
        //print("getNextPlaylistItem "+JSON.stringify(settings.playlist,undefined));
	if (currentPlaylistItem.insequence==1) {
                //print("getNextPlaylistItem insequence");
		// go to next in sequence
		currentPlaylistItemIdx++;	
		if (currentPlaylistItemIdx >= settings.playlist.scenes.length)
			currentPlaylistItemIdx = 0;
	} else {
                //print("getNextPlaylistItem NOT insequence");
		// go to random scene
		if (settings.playlist.scenes.length>1) {
			var tries = 20; // sanity
			var oldIdx = currentPlaylistItemIdx;
			while (((tries--) > 0) && (currentPlaylistItemIdx==oldIdx)) {
				var i = Math.randInt(0, settings.playlist.scenes.length-1);
				// don't jump to scene if the one before it wanted to do to it in sequence
				if (i==0 || settings.playlist.scenes[i-1].insequence!=1)
					currentPlaylistItemIdx = i;
			}
		} else {
			currentPlaylistItemIdx = settings.playlist.scenes.length-1;
		}
	}
	print("Playlist item "+currentPlaylistItemIdx+" of "+settings.playlist.scenes.length);
	// it may be we have no items in our playlist
	if (currentPlaylistItemIdx >= 0 &&
	    currentPlaylistItemIdx < settings.playlist.scenes.length) {
		currentPlaylistItem = settings.playlist.scenes[currentPlaylistItemIdx];
	} else {
		currentPlaylistItem =  {time:15,insequence:0};
		if (settings.vis.scene_length!=undefined)
			currentPlaylistItem.time = settings.vis.scene_length;
	}
	// fixup	
	if (currentPlaylistItem.time==undefined || currentPlaylistItem.time<1) currentPlaylistItem.time=1;
	if (currentPlaylistItem.scene_id==undefined) currentPlaylistItem.scene_id="";
	if (currentPlaylistItem.fade_id==undefined) currentPlaylistItem.fade_id="";
	if (currentPlaylistItem.insequence==undefined) currentPlaylistItem.insequence=0;
}

function changeToQueuedSceneAndSetTime() {
        changeToQueuedScene();
        /* Set the time so the scene knows - it may be doing a transition
          that needs to be correct */
        var idx = renderSceneFind(currentPlaylistItem.scene_id);
        print("SET TIME "+ currentPlaylistItem.time+" for "+currentPlaylistItem.scene_id+" idx "+idx);
        if (idx>=0) 
                renderSceneSet(idx, "Time", currentPlaylistItem.time+1); // ensure time is +1 to account for fades 
}

// -------------------------------------------------------------------- Event Handlers

function onInit() {
	// populate first playlist item
	currentPlaylistItemIdx = -1;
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
          changeToQueuedSceneAndSetTime();     
    } else if (getScenes() && (((!sceneLocked) && sceneTime>currentPlaylistItem.time) || renderScenes()==0))  {
    	oldSceneCount = renderScenes();
    	getNextPlaylistItem();
    	sceneTime = 0;
        // if we weren't waiting for a scene, but we timed out or ran out of scenes...
        // have a go at a new scene!
        changeScene(currentPlaylistItem.scene_id=="" ? getNewScene() : currentPlaylistItem.scene_id, 
                    currentPlaylistItem.fade_id=="" ? getNewFade() : currentPlaylistItem.fade_id);        
        // if we had no scenes loaded, FORCE it - so we don't get the morphyre logo for too long
        if (oldSceneCount==0)
        	changeToQueuedSceneAndSetTime();
        fixSceneTree();
    }
    // check about out updating...
    if (DEVICE_UID!=undefined && DEVICE_UID!="") {
      updateTime += timePass;
      if (updateTime > UPDATE_TIME) {
        updateTime = 0;
        restartUpdater();
      }
    }    
    if (isFirstFrame) {
        /* we must do this because if a renderlist was set up, the time won't have been set on it */
        isFirstFrame = false;
        if (currentPlaylistItemIdx<0) getNextPlaylistItem();
        changeToQueuedSceneAndSetTime();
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
    
    return false;
}

/* Return any info we want to send to the server. */
function getUpdaterInfo() {
  return "";
}

function onUpdaterDownloaded() {
}
