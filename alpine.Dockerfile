FROM alpine

RUN apk add --no-cache gcc cmake git make musl-dev linux-headers

COPY . /c_str_span

WORKDIR /c_str_span

RUN cmake -DCMAKE_BUILD_TYPE='Debug' \
          -DBUILD_TESTING=ON \
          -DC_STR_SPAN_BUILD_TESTING=ON \
          -S . -B build && \
    cmake --build build

CMD cd build && ctest --output-on-failure
