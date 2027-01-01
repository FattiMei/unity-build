#define CHECK(x) do { if (!check(x)) exit(1); } while (0);

static int check(int x);

int main(int argc, char* argv[]) {
    CHECK(argc);
}

