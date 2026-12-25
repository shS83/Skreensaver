
pkgname=Skreensaver
pkgver=0.9.9b
pkgrel=1
pkgdesc="Music-reactive OpenGL screensaver for KDE Plasma Wayland"
arch=('x86_64')
url="https://github.com/shS83/Skreensaver"

depends=(
    'qt6-base'
    'qt6-wayland'
    'wayland'
    'libxcb'
    'libglvnd'
    'libpulse'
)

makedepends=(
    'cmake'
    'ninja'
    'wayland-protocols'
    'pkgconf'
)

source=()
sha256sums=()

build() {
    cmake -S "$startdir" -B "$srcdir/build" \
        -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr

    cmake --build "$srcdir/build"
}

package() {
    DESTDIR="$pkgdir" cmake --install "$srcdir/build"

    install -Dm644 "$startdir/assets/skreensaver.png" \
        "$pkgdir/usr/share/icons/hicolor/256x256/apps/skreensaver.png"

    sed -i 's/^Icon=.*/Icon=skreensaver/' \
        "$pkgdir/usr/share/applications/skreensaver.desktop"
}
