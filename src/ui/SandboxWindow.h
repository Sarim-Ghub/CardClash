// SandboxWindow.h
// Academic Sandbox: add, delete, search, update and display records in each
// custom data structure through forms and buttons. It owns its OWN sample
// structures, so nothing here can affect a running match.

#ifndef CARDCLASH_SANDBOXWINDOW_H
#define CARDCLASH_SANDBOXWINDOW_H

#include <QWidget>

#include "../datastructures/CardStack.h"
#include "../datastructures/CircularLinkedList.h"
#include "../datastructures/DoublyLinkedList.h"
#include "../datastructures/PlayerQueue.h"
#include "../datastructures/SinglyLinkedList.h"

class QComboBox;
class QFormLayout;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;
class StructureCanvas;

class SandboxWindow : public QWidget {
    Q_OBJECT

public:
    explicit SandboxWindow(QWidget* parent = nullptr);

private:
    // The sample structures (separate from any match)
    SinglyLinkedList cards_;
    DoublyLinkedList moves_;
    CircularLinkedList players_;
    CardStack stack_;
    PlayerQueue queue_;

    // One output area per tab
    struct TabView {
        StructureCanvas* canvas = nullptr;
        QLabel* status = nullptr;
        QPlainTextEdit* output = nullptr;
        QLabel* info = nullptr;
    };
    TabView sllView_, dllView_, cllView_, stackView_, queueView_;

    // Singly linked list form
    QSpinBox* sllId_;
    QComboBox* sllColor_;
    QComboBox* sllType_;
    QSpinBox* sllNumber_;
    QSpinBox* sllPosition_;
    // Doubly linked list form
    QSpinBox* dllId_;
    QLineEdit* dllPlayer_;
    QComboBox* dllAction_;
    QLineEdit* dllCard_;
    QLineEdit* dllNote_;
    // Circular list form
    QSpinBox* cllId_;
    QLineEdit* cllName_;
    QSpinBox* cllScore_;
    // Stack form
    QSpinBox* stackId_;
    QComboBox* stackColor_;
    QComboBox* stackType_;
    QSpinBox* stackNumber_;
    // Queue form
    QSpinBox* queueId_;
    QLineEdit* queueName_;
    QLineEdit* queueRoom_;

    QWidget* buildSinglyTab();
    QWidget* buildDoublyTab();
    QWidget* buildCircularTab();
    QWidget* buildStackTab();
    QWidget* buildQueueTab();
    QWidget* makeTabShell(TabView& view, QWidget* form);

    void seedSamples();
    void report(TabView& view, bool ok, const QString& message, const QString& output = QString());
    void refreshAll();
    void refreshSingly();
    void refreshDoubly();
    void refreshCircular();
    void refreshStack();
    void refreshQueue();

    static Card cardFromForm(QSpinBox* id, QComboBox* color, QComboBox* type, QSpinBox* number);
    static QString cardProblem(const Card& card);
};

#endif
