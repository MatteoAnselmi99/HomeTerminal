# tree-sitter at the version neovim declares in cmake.deps/deps.txt.
SUMMARY = "Tree-sitter - libreria di parsing incrementale"
DESCRIPTION = "Solo la libreria C (libtree-sitter): la CLI e' in Rust e \
qui non serve. La usa neovim per evidenziazione e struttura del testo."
HOMEPAGE = "https://tree-sitter.github.io/tree-sitter/"
SECTION = "libs"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=b83e3e9ab94483903b3bc21d9a1d41ed"

SRC_URI = "git://github.com/tree-sitter/tree-sitter.git;protocol=https;nobranch=1;tag=v${PV}"
SRCREV = "d97971e24500218865c05ed1febdee2acf41bae1"

inherit cmake pkgconfig

BBCLASSEXTEND = "native"
