fn main() {
    println!("cargo:rerun-if-changed=csrc/bistable.c");
    println!("cargo:rerun-if-changed=csrc/bistable.h");
    println!("cargo:rerun-if-changed=csrc/bistable_art.c");
    println!("cargo:rerun-if-changed=csrc/bistable_hebrew.c");
    println!("cargo:rerun-if-changed=csrc/bistable_icons.c");
    println!("cargo:rerun-if-changed=csrc/bistable_smooth.c");
    let mut build = cc::Build::new();
    build
        .file("csrc/bistable.c")
        .file("csrc/bistable_art.c")
        .file("csrc/bistable_hebrew.c")
        .file("csrc/bistable_icons.c")
        .file("csrc/bistable_smooth.c")
        .std("c99")
        .warnings(true);
    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("none") {
        build.flag_if_supported("-ffreestanding");
    }
    build.compile("bistable");
}
