import os, subprocess

skip_extensions = ("hpp", "svg", "pdn")

def generateResources():
    try:
        subprocess.run("bin2c.exe --help", stdout=subprocess.DEVNULL)
    except FileNotFoundError:
        raise FileNotFoundError("Unmet dependency: Failed to find bin2c.exe in PATH")

    subdirFilePaths = []
    for subdir in os.listdir("."):
        if os.path.isdir(subdir):
            fileNames = []
            for file in os.listdir(subdir):
                if not file.split(".")[-1] in skip_extensions:
                    inputPath = os.path.join(subdir, file)
                    name = file.replace(".", "_").replace("-", "_")
                    outputFilename = name + ".hpp"
                    outputPath = os.path.join(subdir, outputFilename)
                    
                    subprocess.run(f"bin2c.exe -o {outputPath} -n {name} {inputPath}")
                    
                    fileNames.append(outputFilename)

            if fileNames:
                subdirFilePath = os.path.join(subdir, subdir + ".hpp")
                with open(subdirFilePath, "w") as file:
                    file.write("#pragma once\n\n")
                    file.write(f"namespace {subdir}\n{{\n")

                    for fileName in fileNames:
                        file.write(f"\t#include \"{fileName}\"\n")

                    file.write("}\n")

                subdirFilePaths.append(subdirFilePath)

    with open("resources.hpp", "w") as file:
        file.write("#pragma once\n\n")
        file.write(f"namespace rcs\n{{\n")

        for filePath in subdirFilePaths:
            filePath = filePath.replace("\\", "/")
            file.write(f"\t#include \"{filePath}\"\n")

        file.write("}\n")

if __name__ == "__main__":
    generateResources()
