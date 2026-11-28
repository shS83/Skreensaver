# Skreensaver 0.2.1

KDE Plasma 6:n Wayland-näytönsäästäjä, jossa on kaikki 14 MusiKin visualisaatiota. Asetukset avautuvat omassa Qt 6 -ikkunassa.

## Asennus Arch Linuxissa

Aja komennot puretun `Skreensaver`-hakemiston sisällä. Rakentaminen ja asennus onnistuvat omalle käyttäjälle.

```bash
sudo pacman -S --needed base-devel cmake qt6-base qt6-wayland wayland wayland-protocols libglvnd
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build --parallel
cmake --install build
```

Järjestelmän toistoääneen reagoimiseen tarvitaan `parec`, joka on Archissa osa `libpulse`-pakettia. Äänipalvelimeksi käy joko `pipewire-pulse` tai PulseAudio.

```bash
sudo pacman -S --needed libpulse
```

## Käyttö

1. Avaa sovellusvalikosta **Skreensaver** tai aja `~/.local/bin/skreensaver`.
2. Valitse visualisaatio tai **Satunnainen**. Satunnainen arpoo presetin käynnistyessä. Voit asettaa vaihtovälin milloin tahansa. Valitse minkä tahansa aloitusvisualisaation kanssa **Vaihda visualisaattoria automaattisesti** ja aseta vaihtoväli (1–3600 s), jos haluat uuden presetin myös animaation aikana. Näytöt vaihtavat samaan efektiin yhtä aikaa.
3. **Esikatsele** käyttää ikkunan nykyisiä valintoja heti. Sulje koko näytön esikatselu Escillä.
4. Rastita **Ota automaattinen näytönsäästäjä käyttöön**, säädä joutoaika ja paina **Käytä**. Alkuarvo on 300 s. Nopea toimintatesti onnistuu 5 s viiveellä. Käytä päivittää ajastimen heti ja lisää taustakäynnistyksen seuraaville Plasma-kirjautumisille.

KWin ilmoittaa joutoajan täyttymisestä. Automaattinen näytönsäästäjä avautuu jokaiselle näytölle ja sulkeutuu, kun liikutat hiirtä tai käytät näppäimistöä. Plasma hoitaa lukituksen ja näyttöjen virransäästön omilla ajastimillaan. Skreensaver sulkee visualisaatiot, kun Plasma lukittuu. Aseta Skreensaverin viive Plasman lukitus- ja näytönsammutusviiveitä lyhyemmäksi, jos haluat nähdä animaation ensin.

Valinnainen **Reagoi järjestelmän toistoääneen** lukee järjestelmän oletusäänilähdön monitoria esikatselun tai näytönsäästäjän aikana. Esimerkiksi selaimen tai soittimen oletuslaitteelle lähettämä musiikki näkyy animaatiossa. Golden Torus käyttää myös toiston taajuusspektriä. Ääni analysoidaan muistissa, ja hiljaisuudessa visualisaatio käyttää omaa pulssia. Oletusäänilähtö valitaan jokaisen esikatselun tai säästäjäkerran alussa.

Sulje asetusikkuna jättää ohjelman ilmoitusalueelle ja ajastimen käyntiin. Skreensaverin kuvakkeesta saat asetukset takaisin auki. Kuvakkeen valikosta voi myös esikatsella tallennettua presetiä tai lopettaa ohjelman tältä istunnolta.

Poista automaattikäyttö samasta valintaruudusta ja paina **Käytä**. Asetukset tallentuvat tiedostoon `~/.config/Skreensaver/Skreensaver.conf` XDG-oletuspolulla.
