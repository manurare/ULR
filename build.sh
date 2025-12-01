# If glog,ceres,etc are installed in paths different from /usr/lib
# then ./build.sh -DCMAKE_PREFIX_PATH="/path/to/glog/glog-config.cmake;/path/to/ceres/CeresConfig.cmake"
rm -rf build
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug $1
cmake --build build --target main -j