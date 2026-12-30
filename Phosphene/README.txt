PHOSPHENE 0.1.25

  ROTATION_SECONDS=15 bash run-phosphene.sh
  START_SCENE=your_logo ROTATION_SECONDS=0 bash run-phosphene.sh

Oletuskäynnistys kierrättää kaikkia 62 skeneä. --rotation toimii edelleen.
Ilman local-r5-hakemistoa kiertoon jää 37 itsenäistä skeneä.
Your Logo käyttää mukana tulevaa phosphene.t2n3v3-mallia. Pidä se
ohjelman vieressä. Alkuperäisiin R5-tiedostoihin ei tarvitse tehdä muutoksia.
Jos valittu Your Logo -variaatio epäonnistuu, kierto yrittää kerran purppuraa variaatiota 53.
Valmis malli on luotu Space Grotesk Bold -kirjaimista. Valinnainen
make-logo.py rakentaa mallin uudelleen annetun TTF-tiedoston pohjalta.
Infectious ja Fractal Fly on siirretty PARKED-tilaan.


Ice Cubefield
  START_SCENE=r4_29 bash run-phosphene.sh --r4
  START_SCENE=r4_29 ROTATION_SECONDS=0 bash run-phosphene.sh --r4

Jälkimmäinen pitää skenen ruudulla, kunnes vaihdat sitä nuolinäppäimellä.
Ice.frag piirtää kuusi syvyyskerrosta. Jään muoto, pinnan epätasaisuus,
kuplat ja sisäiset heijastukset lasketaan ajon aikana. Valon taittuminen
käyttää jo piirrettyä näkymää. Efekti on aiempaa raskaampi.
R4-parked.tsv luettelee kierrosta poistetut yhdeksän sovitusta.
Jäljelle jääneiden skenejen tunnisteet ovat ennallaan.

R4-suosikit • 35 sovitusta

  bash run-phosphene.sh --r4
  bash run-phosphene.sh --r4 --demo --fullscreen
  START_SCENE=r4_05 ROTATION_SECONDS=15 bash run-phosphene.sh --r4

Ensimmäinen komento kääntää ohjelman ja käynnistää suosikkikierron.
Tarvitset myös gdk-pixbuf2-kirjaston tekstuurien lataamiseen. Pidä
R4-assets-hakemisto ja shaderit ohjelman vieressä. R4.exe, Wine ja local-r5
ovat tarpeettomia tässä kierrossa. Pelkkä Liquid Genesis käynnistyy valitsimella --liquid.

R4.tsv sisältää tunnisteet ja nimet valintajärjestyksessä. N näyttää nimen.
Vasen ja oikea nuoli vaihtavat skeneä. Oletusaika on 30 sekuntia.
Yhdistelmäkierrossa (--rotation) on yhteensä 62 skeneä (27 + 35).
Se edellyttää local-r5-hakemistoa. Pelkkä R4-kierto ei edellytä sitä.

Valitut R4-efektit on sovitettu C++- ja GLSL-toteutuksiksi. R4-credits.tsv
yhdistää jokaisen sovituksen alkuperäiseen tiedostoon ja tekijään.
Ohjelma ei suorita .r4-skriptejä. Fysiikka, geometrian käsittely, väritys,
kamera ja ajastus voivat erota alkuperäisestä. Esimerkiksi kuutiokentät
käyttävät säteenmarssitusta ja metaballit ruututasoon projisoitua kenttää.
Osa malleista ja tekstuureista tulee omasta R4-paketistasi. Tarkista
niiden jakeluoikeudet ennen mahdollista julkaisua.

Ääni luetaan nyt stereona. Wave Ring ja Wave Zoomer seuraavat molempia
kanavia. Muu analyysi käyttää keskiarvoa. Demo käyttää testisignaalia.
Yksittäisen skenen saa pysymään ruudulla käännöksen jälkeen näin

  ./any-scene . r4_05

Kuvatesti kaikille uusille skeneille käännöksen jälkeen

  bash test-r4.sh

Liquid Genesis

Pura Phosphene omaksi hakemistokseen. Vanhan asennuksen voi jättää paikalleen.
Linux, Bash, C++20 (g++), SDL2, libGL ja libEGL. Äänen lukemiseen tarvitaan
pactl ja parec (Archissa libpulse). Vanha presettikierto käyttää myös Python 3:a.

  bash run-phosphene.sh
  bash run-phosphene.sh --fullscreen
  bash run-phosphene.sh --liquid --demo

Ensimmäinen käynnistys kääntää ohjelman. Oletuksena se kuuntelee järjestelmän
oletusäänilähdön monitoria. Käynnistä musiikki tavallisessa soittimessa.
Jos monitorin avaaminen epäonnistuu, ohjelma tulostaa syyn ja käyttää
synteettistä testisignaalia. Demo ei soita ääntä. --no-hdr ohittaa bloomin ja
HDR-loppukäsittelyn. Palautepuskurit ovat silloinkin liukulukutekstuureja.

N näyttää tai piilottaa nimen. F11 vaihtaa koko ruudun tilaa.
V vaihtaa 165 FPS:n rajan päälle ja pois. Esc lopettaa.

Liquid Genesis ei tarvitse R4- eikä R5-tiedostoja. Sen kolmiulotteinen putki
muotoutuu jatkuvasti. Basso liikuttaa ja laajentaa pintaa, keskitaajuudet
muokkaavat valonauhoja ja diskantti niiden pieniä yksityiskohtia ja virtausta.
Kaksi vuorottelevaa RGBA16F-puskuria kuljettaa valoa kuvasta toiseen.
Nimilappu ja bloom piirretään vasta palautesilmukan jälkeen.

Vanhojen skenejen kierto (oma local-r5 tarvitaan)
  bash run-phosphene.sh --rotation
  R5_ROOT="$HOME/Code/Skreensaver/local-r5" bash run-phosphene.sh --rotation
  ROTATION_SECONDS=45 bash run-phosphene.sh --rotation --fullscreen

Kierrossa vasen/oikea vaihtaa skeneä ja ylös/alas variaatiota.
Liquid Genesis on ensimmäinen. Vanhat skenet käyttävät uusimman
ikkunakorjauksen kamerakerrointa 0.4. Sitä voi säätää CAMERA_SPEED-muuttujalla.
Vanha run-first-light.sh käynnistää edelleen alkuperäisen testiohjelman.

Kuvatesti
  bash run-phosphene.sh --liquid --demo --snapshot --frames 120
Tulos on captures/liquid_genesis.ppm. Demo käyttää kuvakaappaustilassa
kiinteää 1/60 s aika-askelta. Kehitysympäristössä SDL_VIDEODRIVER=offscreen
mahdollistaa testin ilman näyttöä, jos SDL2 ja GL-ajuri tukevat sitä.

Muutokset 0.1.10
Kiertoon jäi 29 skeneä. Metaboid, Metaflow, Cube Spectrum, Simple Logo ja
Trees on merkitty PARKED-tilaan tiedostossa visual-results.tsv.
Metaballin kamera vetäytyy 5 kohtausyksikköä alkuperäisestä paikasta.
Metreille ei ole määritelty muuntosuhdetta. Arvo 0 palauttaa vanhan rajauksen.
Kokeile kauempaa seuraavalla komennolla.

  METABALL_PULLBACK=12 START_SCENE=metaball bash run-phosphene.sh --rotation

Metaballin demo-kuvakaappaukset käyttävät vertailua varten 1/60 s aika-askelta.
