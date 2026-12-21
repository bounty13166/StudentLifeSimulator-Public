#include "Coursework.hpp"
#include "WorldController.hpp"
#include <QBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <array>
#include <QButtonGroup>
#include <QRadioButton>
#include <QVBoxLayout>

// StudyBook

namespace {
// Pair each handbook page's title with its lesson text.
struct Lesson { const char* title; const char* text; };
constexpr std::array<Lesson, 5> lessons{{
    {"Classes and objects", "A class describes a type. An object is one instance of it. Student is a class. The student you play is an object."},
    {"Encapsulation", "A class can keep its data private and provide methods to change it. A meal can update hunger through a method that keeps the value in range."},
    {"Inheritance", "A derived class can reuse behavior from a base class. Energy and Hunger both inherit the value and limits defined by Need."},
    {"Constructors", "A constructor runs when an object is created. The Energy constructor gives a new student their starting energy."},
    {"Polymorphism", "A virtual method can behave differently for each object. The same paint call draws a classroom or a courtyard depending on which room you enter."}
}};
}

// Build the handbook view and connect its page and finish controls.
StudyBook::StudyBook(WorldController* controller) {
    setObjectName("studyBook");
    setAccessibleName(tr("OOP handbook"));
    setMinimumSize(410, 175);
    setMaximumWidth(540);
    setStyleSheet("QFrame#studyBook{background:#fff5df;border:1px solid #b99a69;border-radius:8px;}"
                  "QFrame#studyBook QLabel{color:#253b38;background:transparent;}");
    auto* layout = new QVBoxLayout(this);
    auto* header = new QHBoxLayout;
    header->addWidget(new QLabel(tr("OOP handbook")));
    header->addStretch();
    number_ = new QLabel;
    header->addWidget(number_);
    layout->addLayout(header);
    heading_ = new QLabel;
    auto font = heading_->font();
    font.setBold(true);
    font.setPointSize(13);
    heading_->setFont(font);
    body_ = new QLabel;
    body_->setWordWrap(true);
    layout->addWidget(heading_);
    layout->addWidget(body_);
    auto* nav = new QHBoxLayout;
    back_ = new QPushButton(tr("Previous page"));
    next_ = new QPushButton(tr("Next page"));
    auto* close = new QPushButton(tr("Finish reading"));
    for (auto* button : {back_, next_, close}) button->setMinimumHeight(34);
    nav->addWidget(back_); nav->addWidget(next_); nav->addStretch(); nav->addWidget(close);
    layout->addLayout(nav);
    connect(back_, &QPushButton::clicked, this, [this]{ showPage(page_-1); });
    connect(next_, &QPushButton::clicked, this, [this]{ showPage(page_+1); });
    connect(close, &QPushButton::clicked, this, [controller]{ controller->selectActivity(Activity::Idle); });
    resetPage();
}
// Display the selected lesson and disable navigation beyond the first or last page.
void StudyBook::showPage(int page) {
    page_ = page;
    const auto& lesson = lessons.at(page);
    heading_->setText(tr(lesson.title));
    body_->setText(tr(lesson.text));
    number_->setText(tr("Page %1 of %2").arg(page + 1).arg(lessons.size()));
    back_->setEnabled(page > 0);
    next_->setEnabled(page + 1 < int(lessons.size()));
}

// ExamPaper

// Build the question view and wire choices to the student's answer sheet.
ExamPaper::ExamPaper(WorldController* controller) {
    setObjectName("examPaper");
    setAccessibleName(tr("OOP exam"));
    setMinimumWidth(310);
    setMaximumWidth(430);
    setStyleSheet("QFrame#examPaper{background:#fff4dc;border:2px solid #b59154;border-radius:9px;}"
                  "QFrame#examPaper QLabel,QFrame#examPaper QRadioButton{background:transparent;color:#243331;}"
                  "QRadioButton::indicator{width:12px;height:12px;border-radius:7px;border:1px solid #52706b;background:#fffaf0;}"
                  "QRadioButton::indicator:checked{background:#246958;border:2px solid #193e36;}");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 10, 14, 10);
    heading_ = new QLabel;
    prompt_ = new QLabel;
    prompt_->setWordWrap(true);
    auto questionFont = prompt_->font();
    questionFont.setBold(true);
    prompt_->setFont(questionFont);
    layout->addWidget(heading_);
    layout->addWidget(prompt_);
    choices_ = new QButtonGroup(this);
    // Create a radio button for each possible answer position.
    for (int i = 0; i < static_cast<int>(Exam::questions.front().choices.size()); ++i) {
        auto* choice = new QRadioButton;
        choices_->addButton(choice, i);
        layout->addWidget(choice);
    }
    next_ = new QPushButton;
    layout->addWidget(next_, 0, Qt::AlignRight);
    // Record the selected choice for the current question.
    connect(choices_, &QButtonGroup::idClicked, this, [this](int choice) {
        answers_[page_] = choice;
        next_->setEnabled(true);
    });
    // Advance to the next question or submit the completed sheet.
    connect(next_, &QPushButton::clicked, this, [this, controller] {
        if (page_ + 1 == static_cast<int>(answers_.size())) {
            controller->submitExam(answers_);
        } else {
            ++page_;
            showQuestion();
        }
    });
    hide();
}
// Reset the answer sheet for a new sitting.
void ExamPaper::openPaper() {
    answers_.fill(-1);
    page_ = 0;
    show();
    showQuestion();
}
// Show the current prompt, options and navigation state.
void ExamPaper::showQuestion() {
    const auto& q = Exam::questions[page_];
    heading_->setText(tr("OOP exam  /  Question %1 of %2  /  Pass with %3 correct")
                      .arg(page_ + 1).arg(answers_.size()).arg(Exam::target));
    prompt_->setText(QString::fromUtf8(q.prompt));
    choices_->setExclusive(false);
    // Clear the old selection and replace each option with the new question's text.
    for (int i = 0; i < static_cast<int>(q.choices.size()); ++i) {
        auto* option = choices_->button(i);
        option->setText(QString::fromUtf8(q.choices[i]));
        option->setChecked(false);
    }
    choices_->setExclusive(true);
    choices_->button(0)->setFocus(Qt::OtherFocusReason);
    next_->setText(page_ + 1 == static_cast<int>(answers_.size()) ? tr("Hand in exam") : tr("Next question"));
    next_->setEnabled(false);
}
