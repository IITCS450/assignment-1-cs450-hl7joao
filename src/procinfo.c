#include "common.h"
#include <ctype.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

static void usage(const char *a){
    fprintf(stderr, "Usage: %s <pid>\n", a);
    exit(1);
}

static int isnum(const char *s){
    for (; *s; s++)
        if (!isdigit(*s)) return 0;
    return 1;
}

int main(int c, char **v){
    if (c != 2 || !isnum(v[1])) usage(v[0]);

    char path[256];

    snprintf(path, sizeof(path), "/proc/%s/stat", v[1]);
    FILE *fp = fopen(path, "r");
    if (!fp) {
        perror("stat");
        return 1;
    }

    int pid, ppid;
    char comm[256], state;
    long utime, stime;

    fscanf(fp, "%d %255s %c %d", &pid, comm, &state, &ppid);

    for (int i = 0; i < 9; i++) fscanf(fp, "%*s");

    fscanf(fp, "%ld %ld", &utime, &stime);
    fclose(fp);

    snprintf(path, sizeof(path), "/proc/%s/cmdline", v[1]);
    fp = fopen(path, "r");
    if (!fp) {
        perror("cmdline");
        return 1;
    }

    char cmd[1024];
    int n = fread(cmd, 1, sizeof(cmd) - 1, fp);
    fclose(fp);

    if (n > 0) {
        cmd[n] = '\0';
        for (int i = 0; i < n; i++)
            if (cmd[i] == '\0') cmd[i] = ' ';
    } else {
        strcpy(cmd, "(none)");
    }

    snprintf(path, sizeof(path), "/proc/%s/status", v[1]);
    fp = fopen(path, "r");
    if (!fp) {
        perror("status");
        return 1;
    }

    char line[256];
    long vmrss = -1;
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "VmRSS:", 6) == 0) {
            vmrss = strtol(line + 6, NULL, 10);
            break;
        }
    }
    fclose(fp);

    long ticks = sysconf(_SC_CLK_TCK);
    double cpu = (ticks > 0) ? (double)(utime + stime) / ticks : 0.0;

    printf("PID:%d\n", pid);
    printf("State:%c\n", state);
    printf("PPID:%d\n", ppid);
    printf("Cmd:%s\n", cmd);
    printf("CPU:%.3f\n", cpu);
    if (vmrss >= 0)
        printf("VmRSS:%ld\n", vmrss);
    else
        printf("VmRSS:N/A\n");

    return 0;
}

