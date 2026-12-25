from debian:13

env VCPKG_ROOT=/opt/vcpkg

RUN apt-get update && \
    apt-get install -y \
      git build-essential cmake ninja-build curl zip unzip tar pkg-config linux-libc-dev && \
    git clone https://github.com/microsoft/vcpkg.git ${VCPKG_ROOT} && \
    ${VCPKG_ROOT}/bootstrap-vcpkg.sh
