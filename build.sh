: "${METALCPP_HOME:?METALCPP_HOME must be set to the metal-cpp directory}"
: "${STB_PATH:?STB_PATH must be set to the stb directory}"
: "${SQLITE_HOME:?SQLITE_HOME must be set to the SQLite installation directory}"

mkdir -p build
cd build
cmake ..
make
