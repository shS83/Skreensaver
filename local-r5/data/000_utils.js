function createAllThumbnails() {
  for (i=0;i<getScenes();i++) { 
	var s = getScene(i); 
	if (s.type=="scene") 
      createThumbnail(s.id); 
   }
}