#pragma once

// Helpers for the mods folder (GSFile): what people unzip into it is not always
// laid out like the game, and not always intact.

// The folders of a mod that mirror the game: 'folder' itself, then every folder
// up to three levels down that has its own "Euro" folder or bigfile pair ("My
// mod/Euro/Bnk/..."), by name. "packages" is left out: GSFile adds those itself.
std::vector<std::filesystem::path> FindModRoots( const std::filesystem::path &folder );

// Why a mod's file cannot be used, "" when nothing is wrong. Only a .bnk is
// checked: its header and its table (the payloads are not read).
std::string FindModFileProblem( const std::filesystem::path &path );

// Why a file lying beside a mod's "Euro" folder does nothing ("trainer.ct"), ""
// for a file without a known problem (readme.txt, props.txt).
std::string FindStrayFileProblem( const std::filesystem::path &path );
