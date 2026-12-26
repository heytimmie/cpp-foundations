#include <cstdio>
#include <string>
#include <utility>

// RAII (Resource Acqusition Is Initialization) releases resources that was acquired, simplifies cleanup
// && means rvalue temporary and disposable

class FileHandle
{
  public:
    FileHandle(const std::string &path, const std::string &mode)
    {
        file = std::fopen(path.c_str(), mode.c_str());
        if (!file)
            std::perror("Failed to open file");
    }
    ~FileHandle()
    {
        reset();
    }

    // Delete copy constructor
    FileHandle(const FileHandle &) = delete;
    // Delete copy assignment
    FileHandle &operator=(const FileHandle &) = delete;

    // Move constructor
    FileHandle(FileHandle &&other) noexcept : file(other.release()) {}

    // Move assignment
    FileHandle &operator=(FileHandle &&other) noexcept
    {
        if (this != &other) // Prevent self move
        {
            reset();
            file = other.release();
        }
        return *this;
    }

    // Return raw pointer to file
    FILE *get() const
    {
        return file;
    }

    bool valid() const
    {
        return file != nullptr;
    }

    explicit operator bool() const
    {
        return valid();
    }

    void reset()
    {
        if (file != nullptr)
        {
            std::fclose(file);
            file = nullptr; // Prevent dangling pointer
        }
    }

    FILE *release()
    {
        FILE *ptr = file;
        file = nullptr;
        return ptr;
    }

    bool writeLine(const std::string &line)
    {
        if (!valid())
            return false;
        std::fprintf(file, "%s\n", line.c_str()); // Write formatted text to file
        return true;
    }

  private:
    FILE *file = nullptr;
};

int main()
{
    FileHandle a("test.txt", "w");
    FileHandle b(std::move(a));

    printf("a: %p\n", (void *)a.get());
    printf("b: %p\n", (void *)b.get());

    FileHandle c("c.txt", "w");
    c = std::move(b);
    printf("c before self-move: %p\n", (void *)c.get());
    c = std::move(c);
    printf("b: %p\n", (void *)b.get());
    printf("c after self-move:  %p\n", (void *)c.get());

    FileHandle d("d.txt", "w");
    printf("valid: %d\n", d.valid()); // expect 1
    if (d)
        printf("bool check works\n");
    FileHandle e(std::move(d));
    printf("valid after move: %d\n", d.valid()); // expect 0

    FileHandle f("f.txt", "w");
    f.reset();
    printf("after reset valid: %d\n", f.valid()); // 0
    f.reset();

    FileHandle g("g.txt", "w");
    FILE *raw = g.release();
    printf("after release valid: %d\n", g.valid()); // 0
    std::fclose(raw);

    {
        FileHandle h("h.txt", "w");
        h.writeLine("hello raii");
    } // RAII cleanup

    FileHandle r("h.txt", "r");
    char buf[64];
    std::fgets(buf, sizeof(buf), r.get());
    printf("read back: %s", buf); // hello raii

    return 0;
}