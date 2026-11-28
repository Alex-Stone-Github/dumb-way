{
    description = "Simple wayland dev env";

    inputs = {
        nixpkgs.url = "github:Nixos/nixpkgs/nixos-unstable";
    };

    outputs = { self, nixpkgs }: {
        devShells.x86_64-linux.default =
        let
            pkgs = nixpkgs.legacyPackages.x86_64-linux;
        in
            pkgs.mkShell {
                nativeBuildInputs = [
                    pkgs.meson
                    pkgs.ninja
                    pkgs.pkg-config
                    pkgs.gcc
                    pkgs.wayland-scanner
                ];
                buildInputs = [
                    pkgs.wayland
                    pkgs.wayland-protocols
                    pkgs.libglvnd
                    pkgs.libdrm
                    pkgs.sdl3
                ];
            };
            shellHook = ''
            echo "Welcome to the simpel wayland dev env shell!"
            '';
    };
}
