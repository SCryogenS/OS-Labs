#include <stdlib.h>
#include <unistd.h>
#include <limits.h>

int main(){
    int id;
    int number;
    if (read(0, &id, sizeof(int)) != sizeof(int)){exit(1);}
    if (read(0, &number, sizeof(int)) != sizeof(int)){exit(1);}

    long long result = number;
    if (id == 1){result += 1;}
    else if (id == 2){result *= 2;}
    else if (id == 3){result += 1;}
    else if (id == 4){result *= 3;}
    else{exit(1);}

    if (result > INT_MAX || result < INT_MIN){exit(2);}
    int final_result = result;
    if (write(1, &final_result, sizeof(int)) != sizeof(int)){exit(3);}
    exit(0);
}
