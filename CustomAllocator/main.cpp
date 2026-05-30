#include <memory>
#include <iostream>
#include <vector>
#define BUFSIZE 4096

// ------------------ Very Simple Arena Allocator ------------------------ //
// Reserve a large chunk of contigous memory at the start and allocate data to each
// O(1) - because we do not search for free memory and no book-keeping occurs as we cannot selectively free up 
//        memory in the arena.
// Trade off - We lose the ability to selectively delete data in the chunk as we tie the lifetime of objects to one another,
//             Therefore once we are done we call the reset which simply resets our offset / tracking point to 0

struct Arena
{
    alignas(std::max_align_t)char buf[BUFSIZE];                     // Tells the compiler to assign buf to a memory address suitable for most types
    size_t offset = 0;

    void* alloc(size_t bytes, size_t align = 8)
    {
        // ~(align - 1) flips all the bits in this case (7) which is (00000111) which then becomes (11111000)
        // (offset + align - 1) say offset = 17, then the binary will be (00011000)
        // We then and these two binaries together
        //      00011000                 00101000 = 40
        //      11111000                 11111000 = ~(7)
        //      ---------               ----------
        //      00011000 = 24            00101000 = 40
        //  The purpose of this is to output an aligned which is in a multiple of 8 bytes
        size_t aligned = (offset + align - 1)  & ~(align - 1);

        if (aligned + bytes < BUFSIZE)
        {
            offset = aligned + bytes;                       // Offset by our new calculated aligned value
            std::cout << "buf[" << aligned << "]\n";
            void *ptr = &buf[aligned];
            return ptr;                                     // Return a pointer to the location in buf array where we store our object
        } else
        {
            std::cout << "Out of Space\n";
            return nullptr;
        }
    }

    void reset() { offset = 0; }
};

struct Foo
{
    int val;
    std::string name;

    Foo(int v, std::string n) : val{v}, name{n} {};
};

int main()
{
    Arena arena;
    std::vector<Foo*> objects;
    for (int i = 0; i <= 300; i++) 
    {
        void* mem = arena.alloc(sizeof(Foo));
        if(!mem)                                            // Check if valid to allocate memory; is there enough space?
            break;                                          // If not we exit

        Foo* foo = new (mem) Foo(20, "what am i doing?");
        objects.push_back(foo);
    }

    std::cout << sizeof(Foo) << '\n';                       // Size of int = 4, Size of string = 32, padding also 
    std::cout << arena.offset << std::endl;
    std::cout << sizeof(std::string) << std::endl;          // 32 bytes
    std::cout << sizeof(int) << std::endl;                  // 4 bytes

    for (auto& obj : objects)
    {
        obj->~Foo();                                         // Calls default delete function for each object
    }

    arena.reset();
    return 0;
}