local lumbr = require("lumbr")

assert(type(lumbr) == "table", "o módulo deveria ser uma tabela")
assert(type(lumbr.version) == "function", "version deveria ser uma função")
assert(type(lumbr.version()) == "string", "version() deveria retornar uma string")
assert(require("lumbr") == lumbr, "require deveria retornar sempre o mesmo módulo")

-- O CTest compara esta saída com a versão definida no CMake.
print(lumbr.version())
