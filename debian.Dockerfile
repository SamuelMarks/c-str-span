FROM debian

RUN apt-get update -qq && \
    apt-get install -qy cmake gcc git make pkg-config libc-dev && \
    rm -rf /var/lib/apt/lists/* /var/cache/apt

COPY . /c_str_span

WORKDIR /c_str_span

RUN cmake -DCMAKE_BUILD_TYPE='Debug' \
          -DBUILD_TESTING='ON' \
          -DC_STR_SPAN_BUILD_TESTING='ON' \
          -S . -B 'build' && \
    cmake --build 'build'

CMD cd /c_str_span/build && ctest --output-on-failure
