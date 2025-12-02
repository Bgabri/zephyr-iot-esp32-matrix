{
  description = "development environment with zephyr";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

    zephyr.url = "github:zephyrproject-rtos/zephyr";
    zephyr.flake = false;

    zephyr-nix.url = "github:adisbladis/zephyr-nix";
    zephyr-nix.inputs.nixpkgs.follows = "nixpkgs";
    zephyr-nix.inputs.zephyr.follows = "zephyr";
  };

  outputs = {
    self,
    nixpkgs,
    zephyr-nix,
    ...
  }: let
    pkgs = nixpkgs.legacyPackages.x86_64-linux;
    zephyr = zephyr-nix.packages.x86_64-linux;
    pyPackages = pkgs.python313Packages;
  in {
    devShells.x86_64-linux.default = pkgs.mkShell {
      packages = with pkgs; [
        # zephyr/c/c++
        (zephyr.sdk.override {
          targets = [
            "arm-zephyr-eabi"
            "aarch64-zephyr-elf"
            "xtensa-espressif_esp32s3_zephyr-elf"
          ];
        })
        zephyr.pythonEnv
        zephyr.hosttools

        dtc

        gcc
        cmake
        ninja

        # python dependencies
        python3
        pyPackages.venvShellHook
        pyPackages.virtualenv
        pyPackages.pip
        pyPackages.west
        pyPackages.cmsis-pack-manager
        pyPackages.jsonschema
        pyPackages.pyocd
        pyPackages.tqdm
        pyPackages.pillow
        mcuboot-imgtool

        # protobuf
        pyPackages.protobuf
        pyPackages.grpcio-tools
        protobuf
        gcovr

        # Debugging tools
        esptool
        gdb
        gcc-arm-embedded
        usbutils
      ];

      shellHook = ''
        echo "Zephyr SDK path: ${zephyr.sdkFull}"
        echo "Activating Python development environment..."t
        export VIRTUAL_ENV=./.venv
        if [ ! -d "$VIRTUAL_ENV" ]; then
            virtualenv $VIRTUAL_ENV
          python3 -m venv $VIRTUAL_ENV
        fi
        source $VIRTUAL_ENV/bin/activate
      '';

      postVenvCreation = ''
        unset SOURCE_DATE_EPOCH
        # pip install -r requirements.txt
        pip install sphinx-lint
        pip install hatch-vcs
        pip install hatch-fancy-pypi-readme
      '';
    };
  };
}
