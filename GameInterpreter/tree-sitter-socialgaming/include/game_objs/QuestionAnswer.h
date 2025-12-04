#pragma once
#include <string>
#include <utility>
#include <vector>

class QuestionAnswer {
    public: 
        QuestionAnswer(
            const std::string& kind, 
            const std::string& prompt, 
            const std::vector<std::pair<std::string,std::string>>& questionsAndAnswers) 
            : kind_(kind), prompt_(prompt), questionsAndAnswers_(questionsAndAnswers){}
        
        QuestionAnswer() : kind_("question-answer"), prompt_(""), questionsAndAnswers_(){}
        
        std::string getKind() const{
            return kind_;
        }
        
        std::string getPrompt() const{
            return prompt_;
        }
        
        const std::vector<std::pair<std::string,std::string>>& getQuestionsAndAnswers() const {
            return questionsAndAnswers_;
        }
        
    private:
        std::string kind_;
        std::string prompt_;
        std::vector<std::pair<std::string,std::string>> questionsAndAnswers_;
};

