#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/inotify.h>
#include <unistd.h>
#define MINIMUM 20
#define MAXIMUM 550

int getMaxBrightness() {
  FILE *f = fopen("/sys/class/backlight/amdgpu_bl0/max_brightness", "r");
  if (f == NULL) {
    perror("Max brightness fopen");
    exit(EXIT_FAILURE);
  }

  char buf[128];
  const size_t length = fread(buf, sizeof(char), 127, f);
  if (length < 0) {
    perror("fread");
    exit(EXIT_FAILURE);
  }
  fclose(f);
  return atoi(buf);
}

int main(void) {
  const int maxBrightness = getMaxBrightness();

  const int fd = inotify_init1(0);
  if (fd == -1) {
    perror("inotify_init1");
    exit(EXIT_FAILURE);
  }
  const int watch =
      inotify_add_watch(fd, "/sys/class/backlight/amdgpu_bl0/", IN_MODIFY);
  if (watch == -1) {
    perror("inotify_add_watch");
    exit(EXIT_FAILURE);
  }

  printf("Listening for events.\n");
  for (;;) {
    char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
    const struct inotify_event *event;

    const ssize_t size = read(fd, buf, sizeof(buf));
    if (size == -1 && errno != EAGAIN) {
      perror("read");
      exit(EXIT_FAILURE);
    }
    FILE *brightnessFD =
        fopen("/sys/class/backlight/amdgpu_bl0/brightness", "r");

    if (brightnessFD == NULL) {
      perror("brightness fopen");
      exit(EXIT_FAILURE);
    }

    const size_t length = fread(buf, sizeof(char), 127, brightnessFD);
    if (length < 0) {
      perror("fread");
      exit(EXIT_FAILURE);
    } else if (length > 0) {
      const int n = atoi(buf);
      char buffer[1024];
      int chars = sprintf(
          buffer,
          "hl.monitor({\n output = \"eDP-1\",\n mode = \"preferred\",\n "
          "position = "
          "\"auto\",\n    scale = "
          "\"1.20\",\n    cm = \"hdr\",\n    bitdepth = 10,\n    sdrbrightness "
          "= 1.4,\n    sdrsaturation = 1.35,\n    sdr_max_luminance = %d,})",
          MINIMUM + (int)(((float)n / (float)maxBrightness) *
                          ((float)MAXIMUM - (float)MINIMUM)));
      char *tmpFilePath = ".tempMonitor";
      FILE *file = fopen(tmpFilePath, "w");
      if (file == NULL) {
        perror("file fopen");
        exit(EXIT_FAILURE);
      }
      if (fwrite(buffer, sizeof(char), chars, file) <= 0) {
        perror("fwrite");
        exit(EXIT_FAILURE);
      }
      fclose(file);
      if (rename(tmpFilePath, "/home/USER/.config/hypr/monitors.lua") != 0) {
        perror("rename");
        exit(EXIT_FAILURE);
      }
    }

    fclose(brightnessFD);
  }
  inotify_rm_watch(fd, watch);
  close(fd);
  return EXIT_SUCCESS;
}
