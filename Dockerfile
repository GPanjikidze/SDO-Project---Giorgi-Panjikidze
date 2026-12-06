FROM gcc:14.2 AS build

# Create the folder /app and work inside it.
WORKDIR /app

COPY crack.c .

# Compile the code into a program called crack.
RUN gcc -O2 -static -o crack crack.c -lm

FROM scratch

ARG VERSION=1.0
LABEL version="${VERSION}"

COPY --from=build /app/crack /crack

# Run as a non-root user (65534 = "nobody")
USER 65534:65534

# When the container starts, run /crack.
# Any arguments you pass to docker run like 36 8 1e10 are handed to it.
ENTRYPOINT ["/crack"]
