#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define MAX_COURSES 200
#define FILENAME "gpa_data.dat"

#define GRADE_PASS -1.0
#define GRADE_NON_PASS -2.0
#define GRADE_INVALID -9.9

#define SEM_SUMMER 3
#define SEM_WINTER 4

struct Course {
    int year;
    int semester;
    char subjectName[100];
    double credits;
    char gradeString[5];
};

struct Semester {
    int year;
    int semester;
};

struct GradeMap {
    const char* gradeStr;
    double points;
};

static const struct GradeMap gradeTable[] = {
    {"A+", 4.3}, {"A0", 4.0}, {"A-", 3.7},
    {"B+", 3.3}, {"B0", 3.0}, {"B-", 2.7},
    {"C+", 2.3}, {"C0", 2.0}, {"C-", 1.7},
    {"D+", 1.3}, {"D0", 1.0}, {"D-", 0.7},
    {"F", 0.0},
    {"P", GRADE_PASS},
    {"NP", GRADE_NON_PASS}
};
static const int gradeTableSize = sizeof(gradeTable) / sizeof(gradeTable[0]);

void showMenu();
const char* getSemesterName(int semester);
int loadData(struct Course* courses, const char* filename);
void saveData(const struct Course* courses, int courseCount, const char* filename);
int resetAllData(struct Course* courses, int courseCount, const char* filename);
int addSemester(struct Course* courses, int courseCount);
void editData(struct Course* courses, int courseCount);
int deleteData(struct Course* courses, int courseCount);
double convertGradeToPoints(const char* gradeStr);
int compareSemesters(const void* a, const void* b);
void viewData(const struct Course* courses, int courseCount);
void calculateResults(const struct Course* courses, int courseCount);
void calculateAndPrintGPA(const struct Course* courses, int count, const char* title);
void calculateSpecificSemesterGPA(const struct Course* courses, int courseCount);
void calculateCustomSemesterGPA(const struct Course* courses, int courseCount);

int main() {
    struct Course courses[MAX_COURSES];
    int courseCount = 0;
    int choice;

    printf("--- 학점 관리 프로그램 (계절학기 지원) ---\n");
    courseCount = loadData(courses, FILENAME);
    if (courseCount > 0) {
        printf("저장된 %d개의 과목 데이터를 불러왔습니다.\n", courseCount);
    }
    else {
        printf("저장된 데이터가 없거나 불러오기에 실패했습니다. 새 데이터로 시작합니다.\n");
    }

    do {
        showMenu();
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            choice = -1;
        }

        switch (choice) {
        case 1: courseCount = addSemester(courses, courseCount); break;
        case 2: viewData(courses, courseCount); break;
        case 3: editData(courses, courseCount); break;
        case 4: courseCount = deleteData(courses, courseCount); break;
        case 5: calculateResults(courses, courseCount); break;
        case 6: calculateSpecificSemesterGPA(courses, courseCount); break;
        case 7: calculateCustomSemesterGPA(courses, courseCount); break;
        case 8: saveData(courses, courseCount, FILENAME); break;
        case 9: courseCount = resetAllData(courses, courseCount, FILENAME); break;
        case 0:
        {
            char saveChoice;
            printf("\n종료하기 전에 변경 사항을 저장하시겠습니까? (y/n): ");
            scanf(" %c", &saveChoice);
            if (saveChoice == 'y' || saveChoice == 'Y') {
                saveData(courses, courseCount, FILENAME);
                printf("데이터를 저장하고 프로그램을 종료합니다.\n");
            }
            else {
                printf("데이터를 저장하지 않고 프로그램을 종료합니다.\n");
            }
            break;
        }
        default: printf("! 잘못된 선택입니다.\n"); break;
        }
    } while (choice != 0);

    return 0;
}

void showMenu() {
    printf("\n--- [학점 관리 메인 메뉴] ---\n");
    printf("1. 새 학기 데이터 추가\n");
    printf("2. 입력된 전체 데이터 보기\n");
    printf("3. 기존 데이터 수정\n");
    printf("4. 기존 데이터 삭제\n");
    printf("5. 전체 평균 학점 계산\n");
    printf("6. 특정 학기 성적 보기\n");
    printf("7. 학기 조합 성적 보기\n");
    printf("8. 수동 저장\n");
    printf("9. 전체 데이터 초기화\n");
    printf("0. 프로그램 종료\n");
    printf("---------------------------\n");
    printf("선택 (0-9): ");
}

const char* getSemesterName(int semester) {
    switch (semester) {
    case 1: return "1";
    case 2: return "2";
    case SEM_SUMMER: return "여름";
    case SEM_WINTER: return "겨울";
    default: return "?";
    }
}

int loadData(struct Course* courses, const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (file == NULL) return 0;
    int count = 0;
    while (fread(&courses[count], sizeof(struct Course), 1, file) == 1) {
        count++;
        if (count >= MAX_COURSES) break;
    }
    fclose(file);
    return count;
}

void saveData(const struct Course* courses, int courseCount, const char* filename) {
    FILE* file = fopen(filename, "wb");
    if (file == NULL) {
        printf("! 오류: 파일(%s) 저장 실패.\n", filename);
        return;
    }
    fwrite(courses, sizeof(struct Course), courseCount, file);
    fclose(file);
    printf("총 %d개의 과목 데이터를 저장했습니다.\n", courseCount);
}

int resetAllData(struct Course* courses, int courseCount, const char* filename) {
    int confirm;
    printf("\n! 경고: 모든 데이터를 삭제합니다. (1:계속 / 0:취소): ");
    scanf("%d", &confirm);
    if (confirm == 1) {
        saveData(courses, 0, filename);
        printf("초기화 완료.\n");
        return 0;
    }
    printf("취소되었습니다.\n");
    return courseCount;
}

int addSemester(struct Course* courses, int courseCount) {
    int currentYear, currentSemester;
    printf("\n--- 새 학기 데이터 추가 --- \n");
    printf("학년 (예: 1): ");
    scanf("%d", &currentYear);

    printf("학기 (1: 1학기, 2: 2학기, 3: 여름, 4: 겨울): ");
    scanf("%d", &currentSemester);

    int numCoursesInSemester;
    printf("%d학년 [%s학기]에 몇 과목을 추가하시겠습니까? ", currentYear, getSemesterName(currentSemester));
    scanf("%d", &numCoursesInSemester);

    int addedCount = 0;
    for (int i = 0; i < numCoursesInSemester; i++) {
        int currentIndex = courseCount + addedCount;
        if (currentIndex >= MAX_COURSES) {
            printf("오류: 최대 과목 수 도달.\n");
            break;
        }

        struct Course* c = &courses[currentIndex];
        c->year = currentYear;
        c->semester = currentSemester;

        printf("\n  (%d/%d) 과목명 (공백 없이): ", i + 1, numCoursesInSemester);
        scanf("%s", c->subjectName);

        printf("  학점 (예: 3, 0.5): ");
        scanf("%lf", &c->credits);

        printf("  성적 (예: A+, P, NP): ");
        scanf("%s", c->gradeString);

        for (int j = 0; c->gradeString[j] != '\0'; j++) {
            c->gradeString[j] = toupper(c->gradeString[j]);
        }
        addedCount++;
    }
    printf("%d개의 과목 추가 완료.\n", addedCount);
    return courseCount + addedCount;
}

void editData(struct Course* courses, int courseCount) {
    if (courseCount == 0) {
        printf("수정할 데이터가 없습니다.\n");
        return;
    }
    viewData(courses, courseCount);
    int index;
    printf("\n수정할 번호 입력 (취소: -1): ");
    scanf("%d", &index);

    if (index < 0 || index >= courseCount) return;

    struct Course* c = &courses[index];
    char buffer[100];

    printf("--- 수정 모드 (스킵: . 입력) ---\n");

    printf("  현재 과목명 [%s]: ", c->subjectName);
    scanf("%s", buffer);
    if (strcmp(buffer, ".") != 0) strcpy(c->subjectName, buffer);

    printf("  현재 학점 [%.1f]: ", c->credits);
    scanf("%s", buffer);
    if (strcmp(buffer, ".") != 0) c->credits = atof(buffer);

    printf("  현재 성적 [%s]: ", c->gradeString);
    scanf("%s", buffer);
    if (strcmp(buffer, ".") != 0) {
        for (int j = 0; buffer[j] != '\0'; j++) buffer[j] = toupper(buffer[j]);
        strcpy(c->gradeString, buffer);
    }

    printf("  학년 [%d]: ", c->year);
    scanf("%s", buffer);
    if (strcmp(buffer, ".") != 0) c->year = atoi(buffer);

    printf("  학기 [%d] (1:1학기, 2:2학기, 3:여름, 4:겨울): ", c->semester);
    scanf("%s", buffer);
    if (strcmp(buffer, ".") != 0) c->semester = atoi(buffer);

    printf("수정 완료.\n");
    viewData(courses, courseCount);
}

int deleteData(struct Course* courses, int courseCount) {
    if (courseCount == 0) {
        printf("삭제할 데이터가 없습니다.\n");
        return 0;
    }
    viewData(courses, courseCount);

    char lineBuffer[1024];
    int indicesToDelete[MAX_COURSES];
    int deleteCount = 0;

    printf("\n삭제할 번호를 공백으로 구분해 입력 (예: 0 2): ");
    while (getchar() != '\n');
    if (fgets(lineBuffer, sizeof(lineBuffer), stdin) == NULL) return courseCount;

    char* token = strtok(lineBuffer, " \n\t");
    while (token != NULL && deleteCount < MAX_COURSES) {
        indicesToDelete[deleteCount++] = atoi(token);
        token = strtok(NULL, " \n\t");
    }

    if (deleteCount == 0) return courseCount;

    int isDeleted[MAX_COURSES] = { 0 };
    int actualDeletedCount = 0;

    for (int i = 0; i < deleteCount; i++) {
        int idx = indicesToDelete[i];
        if (idx >= 0 && idx < courseCount && !isDeleted[idx]) {
            isDeleted[idx] = 1;
            actualDeletedCount++;
        }
    }

    if (actualDeletedCount == 0) return courseCount;

    printf("총 %d개 항목 삭제 확인 (1: 예 / 0: 아니오): ", actualDeletedCount);
    int confirm;
    scanf("%d", &confirm);

    if (confirm != 1) return courseCount;

    int j = 0;
    for (int i = 0; i < courseCount; i++) {
        if (!isDeleted[i]) {
            courses[j++] = courses[i];
        }
    }
    printf("삭제 완료 (남은 개수: %d)\n", j);
    return j;
}

double convertGradeToPoints(const char* gradeStr) {
    for (int i = 0; i < gradeTableSize; i++) {
        if (strcmp(gradeStr, gradeTable[i].gradeStr) == 0) return gradeTable[i].points;
    }
    return GRADE_INVALID;
}

int compareSemesters(const void* a, const void* b) {
    const struct Semester* semA = (const struct Semester*)a;
    const struct Semester* semB = (const struct Semester*)b;
    if (semA->year != semB->year) return semA->year - semB->year;
    return semA->semester - semB->semester;
}

void viewData(const struct Course* courses, int courseCount) {
    printf("\n--- [전체 입력 데이터 목록] (총 %d개) ---\n", courseCount);
    if (courseCount == 0) {
        printf("데이터 없음.\n");
        return;
    }

    printf("------------------------------------------------------------------------\n");
    printf("%-4s | %-9s | %-30s | %-5s | %s\n", "번호", "학년-학기", "과목명", "학점", "성적");
    printf("------------------------------------------------------------------------\n");

    for (int i = 0; i < courseCount; i++) {
        const struct Course* c = &courses[i];
        char yearSem[20];
        sprintf(yearSem, "%d-%s", c->year, getSemesterName(c->semester));

        printf("%-4d | %-9s | %-30s | %-5.1f | %s\n",
            i, yearSem, c->subjectName, c->credits, c->gradeString);
    }
    printf("------------------------------------------------------------------------\n");
}

void calculateAndPrintGPA(const struct Course* courses, int count, const char* title) {
    if (count == 0) return;

    double earned = 0, totalGpaCredits = 0, pts43 = 0, pts45 = 0;

    for (int i = 0; i < count; i++) {
        double p = convertGradeToPoints(courses[i].gradeString);
        if (p == GRADE_PASS) {
            earned += courses[i].credits;
        }
        else if (p >= 0) { // A+ ~ F
            totalGpaCredits += courses[i].credits;
            pts43 += courses[i].credits * p;
            pts45 += courses[i].credits * ((p / 4.3) * 4.5);
            if (p > 0) earned += courses[i].credits;
        }
    }

    double gpa43 = (totalGpaCredits == 0) ? 0 : pts43 / totalGpaCredits;
    double gpa45 = (totalGpaCredits == 0) ? 0 : pts45 / totalGpaCredits;

    printf("\n=== %s ===\n", title);
    printf("이수 학점: %.1f\n", earned);
    printf("평균(4.3): %.2f\n", gpa43);
    printf("평균(4.5): %.2f\n", gpa45);
    printf("===================\n");
}

void calculateResults(const struct Course* courses, int courseCount) {
    calculateAndPrintGPA(courses, courseCount, "전체 총점");
}

void calculateSpecificSemesterGPA(const struct Course* courses, int courseCount) {
    if (courseCount == 0) return;
    int y, s;
    printf("\n--- [학기별 성적 조회] ---\n");
    printf("학년: "); scanf("%d", &y);
    printf("학기 (1:1학기, 2:2학기, 3:여름, 4:겨울): "); scanf("%d", &s);

    struct Course sub[MAX_COURSES];
    int subCnt = 0;
    for (int i = 0; i < courseCount; i++) {
        if (courses[i].year == y && courses[i].semester == s) sub[subCnt++] = courses[i];
    }

    char title[50];
    sprintf(title, "%d학년 %s학기 요약", y, getSemesterName(s));

    if (subCnt > 0) calculateAndPrintGPA(sub, subCnt, title);
    else printf("해당 학기 데이터가 없습니다.\n");
}

void calculateCustomSemesterGPA(const struct Course* courses, int courseCount) {
    if (courseCount == 0) return;

    struct Semester uniq[MAX_COURSES];
    int uCnt = 0;

    for (int i = 0; i < courseCount; i++) {
        int found = 0;
        for (int j = 0; j < uCnt; j++) {
            if (uniq[j].year == courses[i].year && uniq[j].semester == courses[i].semester) {
                found = 1; break;
            }
        }
        if (!found) {
            uniq[uCnt].year = courses[i].year;
            uniq[uCnt].semester = courses[i].semester;
            uCnt++;
        }
    }

    qsort(uniq, uCnt, sizeof(struct Semester), compareSemesters);

    printf("\n--- [학기 조합] ---\n");
    for (int i = 0; i < uCnt; i++) {
        printf("  %d: %d학년 %s학기\n", i, uniq[i].year, getSemesterName(uniq[i].semester));
    }
    printf("합산할 번호 입력 (예: 0 2): ");

    char buf[100];
    int sel[MAX_COURSES], selCnt = 0;
    while (getchar() != '\n');
    if (fgets(buf, sizeof(buf), stdin) == NULL) return;

    char* t = strtok(buf, " \n");
    while (t) { sel[selCnt++] = atoi(t); t = strtok(NULL, " \n"); }

    struct Course fin[MAX_COURSES];
    int finCnt = 0;

    for (int i = 0; i < courseCount; i++) {
        for (int k = 0; k < selCnt; k++) {
            int idx = sel[k];
            if (idx >= 0 && idx < uCnt) {
                if (courses[i].year == uniq[idx].year && courses[i].semester == uniq[idx].semester) {
                    fin[finCnt++] = courses[i];
                    break;
                }
            }
        }
    }
    if (finCnt > 0) calculateAndPrintGPA(fin, finCnt, "선택 학기 조합");
    else printf("선택된 데이터가 없습니다.\n");
}