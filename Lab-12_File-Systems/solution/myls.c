#define _DEFAULT_SOURCE
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <pwd.h>
#include <grp.h>
#include <unistd.h>
#include <sys/stat.h>
#include <limits.h>
#include <errno.h>

/* Convert file type and permission bits into an ls-style string. */
static void mode_to_string(mode_t m, char s[11]) {
    s[0] = S_ISDIR(m) ? 'd' : S_ISLNK(m) ? 'l' : S_ISFIFO(m) ? 'p' :
           S_ISCHR(m) ? 'c' : S_ISBLK(m) ? 'b' : S_ISSOCK(m) ? 's' : '-';
    s[1] = (m & S_IRUSR) ? 'r' : '-';
    s[2] = (m & S_IWUSR) ? 'w' : '-';
    s[3] = (m & S_ISUID) ? ((m & S_IXUSR) ? 's' : 'S') : ((m & S_IXUSR) ? 'x' : '-');
    s[4] = (m & S_IRGRP) ? 'r' : '-';
    s[5] = (m & S_IWGRP) ? 'w' : '-';
    s[6] = (m & S_ISGID) ? ((m & S_IXGRP) ? 's' : 'S') : ((m & S_IXGRP) ? 'x' : '-');
    s[7] = (m & S_IROTH) ? 'r' : '-';
    s[8] = (m & S_IWOTH) ? 'w' : '-';
    s[9] = (m & S_ISVTX) ? ((m & S_IXOTH) ? 't' : 'T') : ((m & S_IXOTH) ? 'x' : '-');
    s[10] = '\0';
}

int main(int argc, char *argv[]) {
    const char *dir = (argc > 1) ? argv[1] : ".";
    DIR *dp = opendir(dir);
    if (dp == NULL) {
        perror(dir);
        return 1;
    }

    struct dirent *e;
    int count = 0;
    long total = 0;

    while ((e = readdir(dp)) != NULL) {
        if (e->d_name[0] == '.')
            continue;

        char path[PATH_MAX];
        int written = snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        if (written < 0 || (size_t)written >= sizeof path) {
            fprintf(stderr, "myls: path too long: %s/%s\n", dir, e->d_name);
            continue;
        }

        struct stat st;
        if (lstat(path, &st) < 0) {
            perror(path);
            continue;
        }

        char perms[11];
        mode_to_string(st.st_mode, perms);
        struct passwd *pw = getpwuid(st.st_uid);
        struct group *gr = getgrgid(st.st_gid);
        const char *owner = pw ? pw->pw_name : "?";
        const char *group = gr ? gr->gr_name : "?";

        printf("%8lu %s %2lu %-8s %-8s %8ld %s",
               (unsigned long)st.st_ino, perms,
               (unsigned long)st.st_nlink, owner, group,
               (long)st.st_size, e->d_name);

        if (S_ISLNK(st.st_mode)) {
            char target[PATH_MAX + 1];
            ssize_t n = readlink(path, target, sizeof target - 1);
            if (n < 0) {
                perror("readlink");
            } else {
                target[n] = '\0';
                printf(" -> %s", target);
            }
        }
        printf("\n");
        count++;
        total += (long)st.st_size;
    }

    if (closedir(dp) < 0) {
        perror("closedir");
        return 1;
    }
    printf("%d entries, %ld bytes in total\n", count, total);
    return 0;
}
