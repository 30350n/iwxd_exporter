
target = 50
sep = "// 0x"

lines = []
with open("iw3.hpp", "r") as file:
    for line in file:
        if line.count(sep) == 1:
            splitted = line.split(sep)
            lines.append(sep.join((splitted[0].rstrip().ljust(target), splitted[1])))
        else:
            lines.append(line)
        
with open("iw3.hpp", "w") as file:
    for line in lines:
        file.write(line)
