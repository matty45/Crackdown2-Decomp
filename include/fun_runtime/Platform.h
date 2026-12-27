// Where the game looks for a data file: RuffKing's and Burn's Fundamental/Platform.cpp, whose names these are. CD2 starts
// with "update:\" and "game:\" and puts a later one (downloaded content) in front.
#ifndef FUN_RUNTIME_PLATFORM_H
#define FUN_RUNTIME_PLATFORM_H

unsigned int RetDataFileCount();
const char *const *RetDataFileList();
void AddDataFile(const char *sDataFile);
void ResetDataFiles();

#endif
