fn main() {
    println!("cargo:rerun-if-changed=csrc/halfpane.c");
    println!("cargo:rerun-if-changed=csrc/halfpane.h");
    println!("cargo:rerun-if-changed=csrc/halfpane_art.c");
    println!("cargo:rerun-if-changed=csrc/halfpane_icons.c");
    println!("cargo:rerun-if-changed=csrc/halfpane_smooth.c");
    let mut build = cc::Build::new();
    build
        .file("csrc/halfpane.c")
        .file("csrc/halfpane_art.c")
        .file("csrc/halfpane_icons.c")
        .file("csrc/halfpane_smooth.c")
        .std("c99")
        .warnings(true);
    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("none") {
        build.flag_if_supported("-ffreestanding");
    }
    build.compile("halfpane");
}
