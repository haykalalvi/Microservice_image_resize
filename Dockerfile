

#Describe how to build the container/packages the entire env (reproducible linux env) 
#each layer cached independently


# Specifies the base image, every next instruction builds on top this base (refer to github)
FROM ubuntu:20.04
# Define automatic installation and text encoding
ENV DEBIAN_FRONTEND=noninteractive
ENV LANG=C.UTF-8
ENV LC_ALL=C.UTF-8

# Layer 1 | Install basic toolkit to build in C++
#apt-get -> ubuntu package installer
RUN apt-get -y update && \
    apt-get install -y \
        build-essential \
        wget \
        git \
        cmake \
        libssl-dev \
        pkg-config && \
    rm -rf /var/lib/apt/lists/*

# Layer 2 | Install Boost source code that libasyik needs
RUN mkdir ~/temp && cd ~/temp && \
    wget -q https://archives.boost.io/release/1.83.0/source/boost_1_83_0.tar.gz && \
    tar -zxf boost_1_83_0.tar.gz && \
    cd boost_1_83_0 && \
    ./bootstrap.sh && \
    ./b2 cxxflags="-std=c++17" \
        --with-fiber \
        --with-context \
        --with-atomic \
        --with-date_time \
        --with-filesystem \
        --with-url \
        install && \
    rm -rf ~/temp

# Layer 3 | Install OpenCV
RUN apt-get -y update && \
    apt-get install -y \
        libopencv-dev \
        python3-opencv && \
    rm -rf /var/lib/apt/lists/*

# Layer 4 | Install JSON parsing library
RUN apt-get -y update && \
    apt-get install -y nlohmann-json3-dev && \
    rm -rf /var/lib/apt/lists/*

# Layer 5 | Install and configure building process of libasyik 
RUN cd /tmp && \
    git clone https://github.com/nodefluxio/libasyik.git && \
    cd libasyik && \
    git submodule update --init --recursive && \
    mkdir build && cd build && \
    cmake -DCMAKE_CXX_STANDARD=17 \
          -DLIBASYIK_ENABLE_SOCI=OFF .. && \
    make -j4 && \
    make install && \
    rm -rf /tmp/libasyik

# Layer 6 | Copy project and build 
ARG CACHEBUST=1
WORKDIR /app
COPY . .

# Execute CMakeLists.txt
RUN mkdir -p build && cd build && \
    cmake -DCMAKE_CXX_STANDARD=17 .. && \
    make -j4

# Expose port
EXPOSE 8080
CMD ["./build/image_resize_server"]