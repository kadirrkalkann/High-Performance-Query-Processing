# High Performance Query Processing WS24 - Assignments

## Repository setup
After cloning the repository, it is necessary to generate the TPC-H data used in the exercises once.
To do this, simply execute the following command:
```
    cd data-generator && ./generate-data.sh
```
Also fill in the following personal information, this is required to receive a grade bonus.
- First name: <>
- Surname: <>
- Matriculation number: <>

## Requirements
We assume that you are running x86 linux and have a somewhat recent C++ compiler, as we use C++ 20 features. 
If you do not, some of the assignments we give you may not compile.
It is then up to you to either set up a linux development environment or change the assignment code to work on your platform.

## Assignments
After each exercise session, we will publish a new assignment which is to be completed until the next exercise session.
To see a new assignment, you need to update the fork with the latest changes from the task template repository.
For each assignment, `assignments/<XX>-<task_name>` will contain the instructions in the local README as well as the 
provided skeleton code.

To submit your code, create a branch called `submit-<XX>-<task_name>` and push it. For some exercises, it is 
additionally required to measure the runtime on the zen-4-students server and submit your measurements to the 
leaderboard. Whether this is necessary for the current assignment will be clarified in the task specific README.

## Useful links
- [Course on Moodle](https://www.moodle.tum.de/course/view.php?id=102784)
- [Submission and Leaderboard](https://leaderboard.dis.cit.tum.de/)
- [Assignment Repository](https://gitlab.lrz.de/hpqp-ss24/tasks-template)
