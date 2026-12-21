#pragma once
#include <QFrame>
#include "World.hpp"

// StudyBook

class QLabel;
class QPushButton;
class WorldController;

// Display the handbook one lesson at a time during study.
class StudyBook final : public QFrame {
public:
    explicit StudyBook(WorldController* controller);
    // Reopen the handbook at the first lesson.
    void resetPage() { showPage(0); }
private:
    void showPage(int page);
    int page_ = 0;
    QLabel *heading_, *body_, *number_;
    QPushButton *back_, *next_;
};

// ExamPaper

class QLabel;
class QPushButton;
class QButtonGroup;
class WorldController;

// Collect a choice for each exam question and submit the completed paper.
class ExamPaper final : public QFrame {
public:
    explicit ExamPaper(WorldController* controller);
    void openPaper();
private:
    void showQuestion();
    Exam::Answers answers_{};
    int page_ = 0;
    QLabel* heading_;
    QLabel* prompt_;
    QButtonGroup* choices_;
    QPushButton* next_;
};
