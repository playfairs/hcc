{
  description = "Nix flake to build HCC (Meson-based build wrapper)";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs, ... }:
  let
    mkFor = system: let
      pkgs = import nixpkgs { inherit system; };
    in rec {
      package = pkgs.stdenv.mkDerivation {
        pname = "hcc";
        version = "0.1";
        src = ./.;
        nativeBuildInputs = [ pkgs.meson pkgs.ninja pkgs.pkg-config ];
        buildInputs = [ pkgs.gcc pkgs.libstdcxx ];
        buildPhase = ''
          meson setup build --buildtype=release || meson configure build --buildtype=release
          meson compile -C build -j$(getconf NPROCESSORS_ONLN)
        '';
        installPhase = ''
          mkdir -p $out/bin
          if [ -f build/hcc ]; then
            cp build/hcc $out/bin/
          elif [ -f build/bin/hcc ]; then
            cp build/bin/hcc $out/bin/
          fi
        '';
      };

      devShell = pkgs.mkShell {
        buildInputs = [ pkgs.meson pkgs.ninja pkgs.gcc pkgs.gnumake pkgs.pkg-config ];
      };
    };
  in {
    packages.x86_64-linux = (mkFor "x86_64-linux").package;
    devShells.x86_64-linux.default = (mkFor "x86_64-linux").devShell;

    packages.x86_64-darwin = (mkFor "x86_64-darwin").package;
    devShells.x86_64-darwin.default = (mkFor "x86_64-darwin").devShell;

    packages.aarch64-darwin = (mkFor "aarch64-darwin").package;
    devShells.aarch64-darwin.default = (mkFor "aarch64-darwin").devShell;
  };
}
