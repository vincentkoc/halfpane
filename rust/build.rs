fn main() {
    println!("cargo:rerun-if-changed=src/halfpane.c");
    println!("cargo:rerun-if-changed=src/halfpane.h");
    println!("cargo:rerun-if-changed=src/halfpane_art.c");
    println!("cargo:rerun-if-changed=src/halfpane_icons.c");
    println!("cargo:rerun-if-changed=src/halfpane_smooth.c");
    let mut build = cc::Build::new();
    build
        .file("src/halfpane.c")
        .file("src/halfpane_art.c")
        .file("src/halfpane_icons.c")
        .file("src/halfpane_smooth.c")
        .std("c99")
        .warnings(true);
    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("none") {
        build.flag_if_supported("-ffreestanding");
    }
    build.compile("halfpane");
}
