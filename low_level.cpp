#include <Eigen/Dense>
#include <chrono>
#include <cpr/cpr.h>
#include <iostream>
#include <nlohmann/json.hpp>
#include <string>
#include <thread>
#include <vector>

using json = nlohmann::json;

const std::string PROXY_URL = "http://10.0.2.2:8000";

class Task {
 public:
  int identifiant;
  int size;
  Eigen::MatrixXd a;
  Eigen::VectorXd b;
  Eigen::VectorXd x;
  double time;

  Task(int identifiant, int size)
      : identifiant(identifiant),
        size(size),
        a(Eigen::MatrixXd::Random(size, size)),
        b(Eigen::VectorXd::Random(size)),
        x(Eigen::VectorXd::Zero(size)),
        time(0) {}

  Task(const std::string& texte) {
    json j = json::parse(texte);
    identifiant = j["identifiant"].get<int>();
    size = j["size"].get<int>();
    time = j["time"].get<double>();

    a.resize(size, size);
    b.resize(size);
    x.resize(size);
    for (int i = 0; i < size; i++) {
      for (int k = 0; k < size; k++) {
        a(i, k) = j["a"][i][k].get<double>();
      }
      b(i) = j["b"][i].get<double>();
      x(i) = j["x"][i].get<double>();
    }
  }

  std::string to_json() const {
    std::vector<std::vector<double>> a_vec(size, std::vector<double>(size));
    std::vector<double> b_vec(size);
    std::vector<double> x_vec(size);
    for (int i = 0; i < size; i++) {
      for (int k = 0; k < size; k++) {
        a_vec[i][k] = a(i, k);
      }
      b_vec[i] = b(i);
      x_vec[i] = x(i);
    }

    json j;
    j["identifiant"] = identifiant;
    j["size"] = size;
    j["a"] = a_vec;
    j["b"] = b_vec;
    j["x"] = x_vec;
    j["time"] = time;
    return j.dump();
  }

  void work() {
    auto start = std::chrono::steady_clock::now();
    x = a.partialPivLu().solve(b);
    auto end = std::chrono::steady_clock::now();
    time = std::chrono::duration<double>(end - start).count();
  }
};

void test() {
  std::cout << "Threads Eigen : " << Eigen::nbThreads() << std::endl;
  for (int n : {500, 1000, 2000, 3000}) {
    Task t(0, n);
    t.work();
    std::cout << "Taille " << n << " : " << t.time << " s, erreur "
              << (t.a * t.x - t.b).norm() << std::endl;
  }
}





int main(int argc, char* argv[]) {
  // test de performance
  if (argc > 1 && std::string(argv[1]) == "test") {
    test();
    return 0;
  }

  std::cout << "Minion C++ connecte a " << PROXY_URL << std::endl;

  auto maintenant = [] { return std::chrono::steady_clock::now(); };
  auto secondes = [](auto debut, auto fin) {
    return std::chrono::duration<double>(fin - debut).count();
  };

  while (true) {
    // 1. Recuperer une tache
    auto t0 = maintenant();
    cpr::Response r = cpr::Get(cpr::Url{PROXY_URL});
    auto t1 = maintenant();
    if (r.status_code != 200) {
      std::cerr << "Erreur GET (code " << r.status_code << ") : "
                << r.error.message << std::endl;
      std::this_thread::sleep_for(std::chrono::seconds(2));
      continue;
    }

    // 2. Calculer
    Task task(r.text);
    auto t2 = maintenant();
    task.work();
    auto t3 = maintenant();

    // 3. Renvoyer le resultat
    std::string corps = task.to_json();
    auto t4 = maintenant();
    cpr::Response p = cpr::Post(cpr::Url{PROXY_URL}, cpr::Body{corps},
                                cpr::Header{{"Content-Type", "application/json"}});
    auto t5 = maintenant();
    if (p.status_code != 200) {
      std::cerr << "Erreur POST (code " << p.status_code << ") : "
                << p.error.message << std::endl;
      continue;
    }

    std::cout << "Tache " << task.identifiant << " (taille " << task.size << ")"
              << " | GET " << secondes(t0, t1) << " s"
              << " | JSON->Task " << secondes(t1, t2) << " s"
              << " | work " << secondes(t2, t3) << " s"
              << " | Task->JSON " << secondes(t3, t4) << " s"
              << " | POST " << secondes(t4, t5) << " s" << std::endl;
  }
  return 0;
}
