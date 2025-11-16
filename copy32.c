#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>

#define BUF_SIZE 32

static void print_err(const char *msg) {
    write(2, msg, strlen(msg));
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        print_err("Использование: ./copy32 <входной_файл> <выходной_файл>\n");
        return EXIT_FAILURE;
    }

    const char *src_name = argv[1];
    const char *dst_name = argv[2];

    int src_fd = open(src_name, O_RDONLY);
    if (src_fd < 0) {
        print_err("Ошибка: не удалось открыть входной файл\n");
        return EXIT_FAILURE;
    }

    struct stat st;
    if (fstat(src_fd, &st) < 0) {
        print_err("Ошибка: не удалось получить информацию о файле\n");
        close(src_fd);
        return EXIT_FAILURE;
    }

    mode_t mode = st.st_mode & 0777;

    int dst_fd = open(dst_name, O_WRONLY | O_CREAT | O_TRUNC, mode);
    if (dst_fd < 0) {
        print_err("Ошибка: не удалось открыть выходной файл\n");
        close(src_fd);
        return EXIT_FAILURE;
    }

    if (fchmod(dst_fd, mode) < 0) {
        print_err("Предупреждение: не удалось установить права доступа\n");
    }

    char buf[BUF_SIZE];
    ssize_t n_read;

    while ((n_read = read(src_fd, buf, BUF_SIZE)) > 0) {
        ssize_t written = 0;
        while (written < n_read) {
            ssize_t n = write(dst_fd, buf + written, n_read - written);
            if (n < 0) {
                print_err("Ошибка: сбой записи в выходной файл\n");
                close(src_fd);
                close(dst_fd);
                return EXIT_FAILURE;
            }
            written += n;
        }
    }

    if (n_read < 0) {
        print_err("Ошибка: сбой чтения входного файла\n");
        close(src_fd);
        close(dst_fd);
        return EXIT_FAILURE;
    }

    if (close(src_fd) < 0) {
        print_err("Предупреждение: ошибка при закрытии входного файла\n");
    }

    if (close(dst_fd) < 0) {
        print_err("Предупреждение: ошибка при закрытии выходного файла\n");
    }

    return EXIT_SUCCESS;
}
