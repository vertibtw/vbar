{
  description = "<3";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" ];
      forAllSystems = f: builtins.listToAttrs (map (s: { name = s; value = f s; }) systems);
      pkgsFor = system: nixpkgs.legacyPackages.${system};
    in {
      packages = forAllSystems (system:
        let pkgs = pkgsFor system; in {
          default = pkgs.stdenv.mkDerivation {
            pname = "vbar";
            version = "0.6.7";
            src = ./.;
            nativeBuildInputs = with pkgs; [ cmake pkg-config ];
            buildInputs = with pkgs; [ gtkmm4 gtk4-layer-shell wireplumber ];
          };
        }
      );

      devShells = forAllSystems (system:
        let pkgs = pkgsFor system; in {
          default = pkgs.mkShell {
            buildInputs = with pkgs; [ gcc cmake just pkg-config gtkmm4 gtk4-layer-shell wireplumber ];
            shellHook = ''
              exec fish
            '';
          };
        }
      );

    };
}
