{ pkgs ? import <nixpkgs> {} }:

with pkgs;

mkShell {
    buildInputs =
        let core = [gcc14 clang_18];
            deps = [fmt]; # libatomic_ops provides libatomic
        in core ++ deps;

    # clangd and other tools
    nativeBuildInputs =
      let core = [gnumake];
          devTools = [clang-tools_18 cmake-language-server];
          in core ++ devTools;

    shellHook=
      ''
        export LOCALE_ARCHIVE="${pkgs.glibcLocales}/lib/locale/locale-archive"
      '';
}
