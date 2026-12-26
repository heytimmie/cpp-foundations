#include <iostream>
#include <cstdio>
#include <utility>

struct DestroyBuffer
{
    void operator()(int id) const
    {
        printf("destroyed buffer %d\n", id);
    }
};

struct CloseFile
{
    void operator()(FILE *f) const
    {
        std::fclose(f);
    }
};

template <typename T, typename Deleter> class UniqueHandle
{
  public:
    UniqueHandle(T handle, Deleter deleter) : handle(handle), deleter(deleter) {}
    ~UniqueHandle()
    {
        reset();
    }

    UniqueHandle(const UniqueHandle &) = delete;
    UniqueHandle &operator=(const UniqueHandle &) = delete;

    UniqueHandle(UniqueHandle &&other) noexcept : handle(other.handle), deleter(other.deleter)
    {
        other.handle = T{};
    }

    UniqueHandle &operator=(UniqueHandle &&other) noexcept
    {
        if (this != &other)
        {
            reset();
            handle = other.handle;
            deleter = other.deleter;
            other.handle = T{};
        }
        return *this;
    }

    void reset()
    {
        if (handle != T{})
        {
            deleter(handle);
            handle = T{};
        }
    }

    T get() const
    {
        return handle;
    }

    bool valid() const
    {
        return handle != T{};
    }

    T release()
    {
        T temp = handle;
        handle = T{};
        return temp;
    }

  private:
    T handle;
    Deleter deleter;
};

int main()
{
    UniqueHandle<int, DestroyBuffer> a(42, DestroyBuffer{});
    UniqueHandle<int, DestroyBuffer> b(std::move(a));
    printf("main ending\n");

    UniqueHandle<FILE *, CloseFile> file(std::fopen("x.txt", "w"), CloseFile{});
    UniqueHandle<int, DestroyBuffer> buffer(7, DestroyBuffer{});
    printf("file valid: %d, buffer valid: %d\n", file.valid(), buffer.valid());
    printf("buffer id: %d\n", buffer.get());

    return 0;
}