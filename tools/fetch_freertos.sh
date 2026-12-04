#!/usr/bin/env bash
# fetch_freertos.sh - download and build the FreeRTOS kernel for the module 04 RTOS topics
#
# Clones FreeRTOS-Kernel at a pinned release tag, then builds the kernel, its
# POSIX/Linux port (each FreeRTOS task runs on a host thread) and the course's
# freertos_hooks.c into one static library. Everything goes into
# 04_concurrency_and_rtos/freertos/build/, which git ignores:
#
#   build/FreeRTOS-Kernel/   the kernel sources, at tag $TAG
#   build/include/           every header a program needs, with FreeRTOSConfig.h
#   build/libfreertos.a      the compiled kernel
#
# A program then builds with one command, for example from a topic's examples/:
#   gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include file.c \
#       ../../freertos/build/libfreertos.a -pthread -o file && ./file
#
# Run it again after editing FreeRTOSConfig.h: the kernel is compiled with it.
# Needs git, gcc and ar.
set -euo pipefail

TAG=V11.2.0
URL=https://github.com/FreeRTOS/FreeRTOS-Kernel.git

cd "$(dirname "$0")/../04_concurrency_and_rtos/freertos"
K=build/FreeRTOS-Kernel
P=$K/portable/ThirdParty/GCC/Posix

mkdir -p build
if [[ ! -d $K ]]; then
  echo "fetch_freertos: cloning FreeRTOS-Kernel $TAG"
  git -c advice.detachedHead=false clone --quiet --depth 1 --branch "$TAG" "$URL" "$K"
fi
have=$(git -C "$K" describe --tags 2>/dev/null || echo unknown)
if [[ $have != "$TAG" ]]; then
  echo "fetch_freertos: $K is at $have, expected $TAG. Delete build/ and run again." >&2
  exit 1
fi

rm -rf build/include build/obj build/libfreertos.a
mkdir -p build/include build/obj
cp "$K"/include/*.h "$P/portmacro.h" FreeRTOSConfig.h build/include/

# The kernel is third-party code: built with its own (GNU) dialect, without the
# course's warning flags and without sanitizers. Its POSIX port switches tasks
# with signals, which the sanitizers do not model.
kernel_srcs=("$K/tasks.c" "$K/queue.c" "$K/list.c" "$K/timers.c" "$K/event_groups.c"
             "$K/stream_buffer.c" "$K/portable/MemMang/heap_4.c" "$P/port.c"
             "$P/utils/wait_for_event.c")
for src in "${kernel_srcs[@]}"; do
  gcc -std=gnu11 -O2 -g -w -Ibuild/include -I"$P" -c "$src" \
      -o "build/obj/$(basename "${src%.c}").o"
done
# The hooks are course code: strict warnings.
gcc -std=c17 -Wall -Wextra -Wpedantic -Werror -O2 -g -Ibuild/include -c freertos_hooks.c \
    -o build/obj/freertos_hooks.o

ar rcs build/libfreertos.a build/obj/*.o
rm -rf build/obj
echo "fetch_freertos: built $(pwd)/build/libfreertos.a (FreeRTOS-Kernel $TAG)"
