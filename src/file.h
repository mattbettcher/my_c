#include <string.h>
#include <stdlib.h>
#include "types.h"

char* read_file(const char* filename, size_t* len) 
{
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("Error: Could not open file '%s'\n", filename);
        exit(1);
    }
    
    fseek(file, 0, SEEK_END);
    long fileSize = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char* buffer = (char*)malloc(fileSize + 1);
    if (!buffer) {
        printf("Error: Could not allocate memory\n");
        fclose(file);
        exit(1);
    }
    
    size_t bytesRead = fread(buffer, 1, fileSize, file);
    buffer[bytesRead] = '\0';
    fclose(file);
    
    *len = bytesRead;
    return buffer;
}

char* get_dir(const char* filePath, char* dirPath, size_t dirPathSize) 
{
    const char* lastSlash = strrchr(filePath, '/');
    if (lastSlash) {
        size_t dirLen = lastSlash - filePath;
        strncpy(dirPath, filePath, dirLen < dirPathSize ? dirLen : dirPathSize - 1);
        dirPath[dirLen < dirPathSize ? dirLen : dirPathSize - 1] = '\0';
    } else {
        dirPath[0] = '\0';
    }
    return dirPath;
}

char* remove_extension(const char* fileName) 
{
    char* name = (char*)calloc(strlen(fileName), 1);
    size_t len = strcspn(fileName, ".");
    strncpy(name, fileName, len);
    return name;
}

char* add_extension(const char* fileName, const char* ext) 
{
    size_t len = strlen(fileName);
    size_t ext_len = strlen(ext);
    char* name = (char*)calloc(len + ext_len + 1, 1);
    strncpy(name, fileName, len);
    strncpy(name+len, ext, ext_len);
    name[len + ext_len] = '\0';
    return name;
}

bool write_file(const char* outputFile, const char* asmContent) 
{
    FILE* outFile = fopen(outputFile, "w");
    if (!outFile) {
        printf("Error: Could not open output file '%s'\n", outputFile);
        return false;
    }
    
    fprintf(outFile, "%s", asmContent);
    fclose(outFile);
    return true;
}