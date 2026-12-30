/** We have:

	scene ID = the name of the scene (metaflow, biotunnel etc)
	scheme ID = the name of the colour scheme
	ID = the unique name of the scene with the colour scheme - usually scene_id + "_" + scheme_id (but not guaranteed)
	type = "scene", "fade", "overlay" etc

sceneIds = list of scene IDs
sceneInfo = array of scene information (id, type, scene_id, scheme_id)
*/

/** Get the scene info from Morphyre */
<% 
    var n=getScenes();
    var result = [];
    for (i=0;i<n;i++) {
      result[i] = getScene(i);
    };    
%>
var sceneInfo = <%= JSON.stringify(result, undefined) %>;
// scan sceneInfo to collate the different IDs
var sceneIds = new Array();
var sceneInfoLength = 0;
for (i in sceneInfo) {
	var scene = sceneInfo[i];
	if (scene.type == "scene") {
		sceneInfoLength++;
		var exists = false;
		for (j in sceneIds)
			if (sceneIds[j] == scene.scene_id) {
				exists = true;
				break;
			}
		if (!exists)
			sceneIds[sceneIds.length] = scene.scene_id;
	}
}

/** Returns the full scene info structure for all colour schemes for the given scene ID  */
function getSchemesForScene(scene_id) {
	var schemes = [];
	for (i in sceneInfo)
		if (sceneInfo[i].scene_id == scene_id)
			schemes[schemes.length] = sceneInfo[i];
	return schemes;
}

/** Return a random scene id */
function getNewScene() {
  var idx = 0;
  var tries = 20;
  do {    
    idx = Math.floor(Math.random()*sceneInfoLength);
    tries--;
  } while (sceneInfo[idx].type != "scene" && tries>0);
  if (tries==0) return "";
  return sceneInfo[idx].id;
}

function sendCommand(command) {
  if (window.XMLHttpRequest) { // code for IE7+, Firefox, Chrome, Opera, Safari
    xmlhttp=new XMLHttpRequest();
  } else {// code for IE6, IE5
    xmlhttp=new ActiveXObject("Microsoft.XMLHTTP");
  }
  xmlhttp.open("GET","cmd.js?cmd="+command, true);
  xmlhttp.send();
  //document.write(xmlhttp.responseText); // use if open(.., false) for debug
}
