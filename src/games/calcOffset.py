sizeDict = {
    "int" : 4,
    "uint32_t" : 4,
    "float" : 4,
    "short" : 2,
    "uint16_t" : 2,
    "char" : 1,
    "void*" : 4,
    "bool" : 4,
}

def calcOffset(string, start=0x0):
    offset = 0
    for line in string.split("\n"):
        t, name = line.strip().split(" ")

        if t.endswith("*"):
            size = sizeDict["void*"]
        else:
            size = sizeDict[t]

        if "[" in name:
            arraySize = int(name.split("[")[1].split("]")[0])
            size *= arraySize

        offset += size

    #print(f"offset: 0x{hex(offset + start)[2:].upper()} (raw: 0x{hex(offset)[2:].upper()})")
    print(f"uint8_t unknown_0x{hex(start)[2:].upper()}[0x{hex(offset)[2:].upper()}];".ljust(48) + f"// 0x{hex(start)[2:].upper()}")
    print(f"// 0x{hex(start + offset)[2:].upper()}")
    #return offset + start, offset
