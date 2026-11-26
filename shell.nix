{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  nativeBuildInputs = with pkgs; [
    gcc
    gnumake
    clang-tools
    cmake
    codespell
    cppcheck
    doxygen
    gtest
    lcov
    vcpkg
    vcpkg-tool
  ];

  buildInputs = with pkgs; [];
}
