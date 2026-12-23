# HelloWallpapeer
- 一个基于Metal接口的壁纸渲染程序，macOS原生。

## 特点
1. 占用空间小。
2. 支持mp4,jpg,jpeg,png格式的动态或静态壁纸，可自由导入或删除。

## 安装方法
- 源码编译安装
- 需要xcode环境。
  1. 下载metal-cpp
  2. brew安装sqlite或源码编译，将sqlite3.h放到3rdparty下的sqlite3目录下。
  3. 下载STB。
  4. brew安装SDL3。
  5. 当前目录有如下脚本，build.sh，设置好metal-cpp，sqlite和STB路径。执行脚本进行编译。
    ```
        export METALCPP_HOME=
        export STB_PATH=
        export SQLITE_HOME=
        mkdir build
        cd build
        cmake ..
        make
    ```
  6. 在当前目录下运行./run.sh启动程序。 

