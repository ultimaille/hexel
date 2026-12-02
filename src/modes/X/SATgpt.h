
#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <set>
#include <vector>

namespace SATgpt{
enum class Val {
    Unknown,
    False,
    True
};

struct Literal {
    int var;
    bool value;

    bool operator<(const Literal& other) const {
        if(var != other.var)
            return var < other.var;

        return value < other.value;
    }

    bool operator==(const Literal& other) const {
        return var == other.var &&
            value == other.value;
    }
};

using Term = std::vector<Literal>;
void show_term (std::vector<Term> expr){
    std::cerr << "\nExpr :\n";
    for (auto term : expr) {
        std::cerr << "\n|| ";
        for (auto it : term) std::cerr << (it.value ? "X_" : "!X_") << it.var << " && ";
    }
    };



struct Constraint {
    // term1 || term2 || ...
    std::vector<Term> terms;

    bool operator<(const Constraint& other) const {
        return terms < other.terms;
    }
};


class Solver {
public:
    explicit Solver(int variable_count)
        : m_values(variable_count,Val::Unknown)
    {
    }

    // ------------------------------------------------------------
    // A = true / false
    // ------------------------------------------------------------

    void force(int var,bool value) {
        m_values[var] = value
            ? Val::True
            : Val::False;
    }

    // ------------------------------------------------------------
    // Ajoute :
    //
    //   (term1) || (term2) || ...
    //
    // Exemple :
    //
    //   (A && B) || (C && D)
    //
    // avec :
    //
    //   add_or({
    //       {{A, true}, {B, true}},
    //       {{C, true}, {D, true}}
    //   });
    // ------------------------------------------------------------

    
    void add_or(std::vector<SATgpt::Term>& terms) {
        Constraint constraint;
        constraint.terms = terms;// std::vector<Term>(terms);

        normalize(constraint);

        // Le std::set élimine automatiquement les contraintes
        // identiques.
        m_constraints.insert(std::move(constraint));
    }

    void add_or(std::initializer_list<Term> terms) {
        Constraint constraint;
        constraint.terms = std::vector<Term>(terms);

        normalize(constraint);

        // Le std::set élimine automatiquement les contraintes
        // identiques.
        m_constraints.insert(std::move(constraint));
    }



    // ------------------------------------------------------------
    // Résolution
    // ------------------------------------------------------------

    bool solve() {
        m_best_values.clear();
        m_best_true_count = m_values.size() + 1;
        m_has_best = false;

        search();

        if(!m_has_best)
            return false;

        m_values = m_best_values;
        return true;
    }

    // ------------------------------------------------------------
    // Résultat
    // ------------------------------------------------------------

    bool value(int var) const {
        return m_values[var] == Val::True;
    }

    Val state(int var) const {
        return m_values[var];
    }

    std::size_t constraint_count() const {
        return m_constraints.size();
    }

private:
    std::vector<Val> m_values;

    std::set<Constraint> m_constraints;

    // Meilleure solution trouvee : celle qui minimise le nombre de true.
    std::vector<Val> m_best_values;
    std::size_t m_best_true_count = 0;
    bool m_has_best = false;

    enum class State {
        Impossible,
        Pending,
        Satisfied
    };

    // ============================================================
    // Normalisation
    // ============================================================

    static void normalize(Constraint& constraint) {
        // --------------------------------------------------------
        // 1. Trier les littéraux de chaque terme
        // 2. Supprimer les littéraux identiques
        // --------------------------------------------------------

        for(Term& term : constraint.terms) {
            std::sort(
                term.begin(),
                term.end()
            );

            term.erase(
                std::unique(
                    term.begin(),
                    term.end()
                ),
                term.end()
            );
        }

        // --------------------------------------------------------
        // 3. Trier les termes
        // --------------------------------------------------------

        std::sort(
            constraint.terms.begin(),
            constraint.terms.end()
        );

        // --------------------------------------------------------
        // 4. Supprimer les termes identiques
        // --------------------------------------------------------

        constraint.terms.erase(
            std::unique(
                constraint.terms.begin(),
                constraint.terms.end()
            ),
            constraint.terms.end()
        );
    }

    // ============================================================
    // Evaluation d'un terme
    // ============================================================

    State eval_term(const Term& term) const {
        bool all_true = true;

        for(const Literal& literal : term) {
            Val value = m_values[literal.var];

            if(value == Val::Unknown) {
                all_true = false;
                continue;
            }

            bool actual =
                value == Val::True;

            if(actual != literal.value)
                return State::Impossible;
        }

        return all_true
            ? State::Satisfied
            : State::Pending;
    }

    // ============================================================
    // Evaluation d'une contrainte
    //
    // term1 || term2 || ...
    // ============================================================

    State eval_constraint(
        const Constraint& constraint
    ) const {
        bool pending = false;

        for(const Term& term : constraint.terms) {
            State state = eval_term(term);

            if(state == State::Satisfied)
                return State::Satisfied;

            if(state == State::Pending)
                pending = true;
        }

        return pending
            ? State::Pending
            : State::Impossible;
    }

    // ============================================================
    // Propagation
    // ============================================================

    bool propagate() {
        bool changed;

        do {
            changed = false;

            for(const Constraint& constraint :
                m_constraints) {

                int possible = 0;

                const Term* last = nullptr;

                for(const Term& term :
                    constraint.terms) {

                    State state = eval_term(term);

                    if(state == State::Satisfied)
                        break;

                    if(state == State::Pending) {
                        ++possible;
                        last = &term;
                    }
                }

                State constraint_state =
                    eval_constraint(constraint);

                // Aucun terme ne peut satisfaire
                // la contrainte.
                if(constraint_state ==
                    State::Impossible) {
                    return false;
                }

                // Un seul terme peut encore satisfaire
                // la contrainte.
                if(possible == 1) {
                    for(const Literal& literal :
                        *last) {

                        Val wanted =
                            literal.value
                            ? Val::True
                            : Val::False;

                        if(m_values[literal.var] ==
                            Val::Unknown) {

                            m_values[literal.var] =
                                wanted;

                            changed = true;
                        } else if(
                            m_values[literal.var] !=
                            wanted) {

                            return false;
                        }
                    }
                }
            }

        } while(changed);

        return true;
    }

    // ============================================================
    // Choix de la prochaine variable
    // ============================================================

    int choose_variable() const {
        std::vector<int> score(
            m_values.size(),
            0
        );

        for(const Constraint& constraint :
            m_constraints) {

            if(eval_constraint(constraint) ==
                State::Satisfied) {
                continue;
            }

            for(const Term& term :
                constraint.terms) {

                if(eval_term(term) ==
                    State::Impossible) {
                    continue;
                }

                for(const Literal& literal :
                    term) {

                    if(m_values[literal.var] ==
                        Val::Unknown) {

                        ++score[literal.var];
                    }
                }
            }
        }

        int best = -1;

        for(int i = 0;
            i < static_cast<int>(m_values.size());
            ++i) {

            if(m_values[i] != Val::Unknown)
                continue;

            if(best == -1 ||
                score[i] > score[best]) {

                best = i;
            }
        }

        return best;
    }

    // ============================================================
    // Vérifie si toutes les contraintes sont satisfaites
    // ============================================================

    bool all_satisfied() const {
        for(const Constraint& constraint :
            m_constraints) {

            if(eval_constraint(constraint) !=
                State::Satisfied) {

                return false;
            }
        }

        return true;
    }

    // ============================================================
    // Backtracking
    // ============================================================

    void search() {
        if(!propagate())
            return;

        const std::size_t true_count = static_cast<std::size_t>(
            std::count(m_values.begin(), m_values.end(), Val::True)
        );

        // Borne inferieure : les true deja affectes sont irreversibles.
        if(true_count >= m_best_true_count)
            return;

        // Une fois toutes les contraintes satisfaites, mettre toutes
        // les variables inconnues a false est toujours optimal ici.
        if(all_satisfied()) {
            std::vector<Val> candidate = m_values;
            for(Val& value : candidate) {
                if(value == Val::Unknown)
                    value = Val::False;
            }

            m_best_true_count = true_count;
            m_best_values = std::move(candidate);
            m_has_best = true;
            return;
        }

        const int var = choose_variable();
        if(var == -1)
            return;

        const std::vector<Val> saved = m_values;

        // Essayer false en premier.
        m_values[var] = Val::False;
        search();

        m_values = saved;
        m_values[var] = Val::True;
        search();

        m_values = saved;
    }
};


// ================================================================
// Exemple
// ================================================================

//int main() {
//    // Variables : 0, 1, 2, 3, 4, 5
//    Solver solver(6);
//
//    // 0 = true
//    solver.force(0,true);
//
//    // ------------------------------------------------------------
//    // (0 && 1) || (2 && 3) || (!0 && !1 && !2 && !3)
//    // ------------------------------------------------------------
//
//    solver.add_or({
//        {
//            {0, true},
//            {1, true}
//        },
//        {
//            {2, true},
//            {3, true}
//        },
//        {
//            {0, false},
//            {1, false},
//            {2, false},
//            {3, false}
//        }
//        });
//
//    // ------------------------------------------------------------
//    // Même contrainte, mais avec les éléments permutés.
//    //
//    // Elle ne sera pas ajoutée une deuxième fois.
//    // ------------------------------------------------------------
//
//    solver.add_or({
//        {
//            {3, true},
//            {2, true}
//        },
//        {
//            {1, true},
//            {0, true}
//        },
//        {
//            {3, false},
//            {2, false},
//            {1, false},
//            {0, false}
//        }
//        });
//
//    // ------------------------------------------------------------
//    // !(4 && 5)
//    // ------------------------------------------------------------
//
//    solver.not_and({4, 5});
//
//    // ------------------------------------------------------------
//    // (1 && 4) || (!2 && 5)
//    // ------------------------------------------------------------
//
//    solver.add_or({
//        {
//            {1, true},
//            {4, true}
//        },
//        {
//            {2, false},
//            {5, true}
//        }
//        });
//
//    std::cout
//        << "Nombre de contraintes : "
//        << solver.constraint_count()
//        << '\n';
//
//    if(solver.solve()) {
//        std::cout << "Solution trouvee :\n";
//
//        for(int i = 0; i < 6; ++i) {
//            std::cout
//                << i
//                << " = "
//                << (solver.value(i)
//                    ? "true"
//                    : "false")
//                << '\n';
//        }
//    } else {
//        std::cout
//            << "Pas de solution.\n";
//    }
//
//    return 0;
//}
};