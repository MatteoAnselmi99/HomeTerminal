SUMMARY = "Tree-sitter - libreria di parsing incrementale"
DESCRIPTION = "Solo la libreria C (libtree-sitter): la CLI e' in Rust e \
qui non serve. La usa neovim per evidenziazione e struttura del testo."
HOMEPAGE = "https://tree-sitter.github.io/tree-sitter/"
SECTION = "libs"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=b83e3e9ab94483903b3bc21d9a1d41ed"

# La versione e' quella dichiarata in cmake.deps/deps.txt di neovim
# 0.12.6: neovim chiede almeno la 0.25, e restare allineati a upstream
# evita di scoprire incompatibilita' dell'ABI dei parser a scheda accesa.
SRC_URI = "git://github.com/tree-sitter/tree-sitter.git;protocol=https;nobranch=1;tag=v${PV}"
SRCREV = "d97971e24500218865c05ed1febdee2acf41bae1"

inherit cmake pkgconfig

# neovim-native (che serve a cross-compilare neovim) ne ha bisogno anche
# lui: il suo CMake la cerca come REQUIRED.
BBCLASSEXTEND = "native"
