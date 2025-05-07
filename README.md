# High Performance Query Processing SS25 - Assignments

## Organizational stuff
After forking the repository, please give us (Pascal Ginter, Bohyun Lee) access to your fork. For this, navigate to `Manage` -> `Members` -> `Invite members`. As role, choose `Reporter`.

Also fill in the following personal information, so we can identify you for grading.
- First name: <>
- Surname: <>
- Matriculation number: <>
- Leaderboard alias: <>

## Repository setup
After cloning the repository, it is necessary to generate the TPC-H data used in the exercises once.
To do this, simply execute the following command:
```
    cd data-generator && ./generate-data.sh
```

## Requirements
We assume that you are running x86 linux and have a somewhat recent C++ compiler, as we use C++ 20 features. 
If you do not, some of the assignments we give you may not compile.
It is then up to you to either set up a linux development environment or change the assignment code to work on your platform.

In addition to standard C++, we use the library [fmt](fmt.dev) for formatting strings, thus simplifying the generation of C++ code.

The libraries [Get Started](https://fmt.dev/11.1/get-started/) page includes installation instructions for Debian/Ubuntu, Homebrew, Conda and vcpkg as well as building from source.

## Assignments
After each exercise session, we will publish a new assignment which is to be completed until the next exercise session.
To see a new assignment, you need to update the fork with the latest changes from the task template repository.
For each assignment, `assignments/assignment-<X>.md` will contain the instructions for the current week.

To submit your code, create a branch called `week<X>` and push it. 

## How to use
Use `make <query-name>` for end-to-end compilation of a given query. The resulting executable will be in `queries/executables/<query-name>.out`. You can use usual debugging tools like `gdb` to debug runtime issues.

You can inspect the generated code in `queries/gen/<query-name>.cpp`. This can help you with compilation issues or logical issues in your generated code. 

## Submitting to the leaderboard
Use `python3 submit.py <query-name> <data-location>` to measure and submit the runtime for an existing executable. Your time will be visible on the leaderboard website after refreshing the page.

Before submitting, make sure you have added an alias under which you will appear on the leaderboard to this README. For competitive performance, make sure you have compiled the executable with `target=release`.

# Reference implementation
You can find a reference single-threaded implementation using the standard library on the branch `reference`.

## Useful links
- [Course on Moodle](https://www.moodle.tum.de/course/view.php?id=106626)
- [Submission and Leaderboard](https://hpqp-leaderboard.dis.cit.tum.de/)
- [Assignment Repository](https://gitlab.lrz.de/hpqp-ss25/tasks-template)
