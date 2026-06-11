#include <iostream>
#include <cmath>
#include <random>
#include <vector>
#include <fstream> 
#include <iomanip>

using namespace std;

const double PI = 3.14159265358979323846;
const double A = 50.0;  // Basepris (EUR/MWh)
const double B = 20.0;  // Sesongsvingning (EUR/MWh)


double seasonal(double year_fraction) {
    return A + B * cos(2 * PI * year_fraction);
}


// Funksjon som beregner den eksakte teoretiske forventede snittprisen analytisk basert på SDE-en
double calculate_analytical_expected_price(
    double T1, double T2, 
    double X0, double Y0,
    double alpha, double mu_P,
    double beta, double lambda_P, double jump_mean_P) 
{
    double duration = T2 - T1;

    // 1. Integrert sesongkomponent (L)
    double L_integral = A + B * (sin(2.0 * PI * T2) - sin(2.0 * PI * T1)) / (2.0 * PI * duration);

    // 2. Integrert kontinuerlig OU (X)
    double X_integral = mu_P + (X0 - mu_P) * (exp(-alpha * T1) - exp(-alpha * T2)) / (alpha * duration);

    // 3. Integrert OU med hopp (Y)
    double expected_Y_inf = (lambda_P * jump_mean_P) / beta; 
    double Y_integral = expected_Y_inf + (Y0 - expected_Y_inf) * (exp(-beta * T1) - exp(-beta * T2)) / (beta * duration);

    return L_integral + X_integral + Y_integral;
}


// Ren fysisk Monte Carlo-simulering som regner ut forventet snittpris basert på SDE-en
double run_monte_carlo(
    int mc_simulations, double T1, double T2,
    double X0, double Y0,
    double alpha, double mu_P, double sigma,
    double beta, double zeta, double gamma,
    double lambda_P, double jump_mean_P, double jump_std,
    mt19937& gen) 
{
    const int hours_in_year = 8760;
    const double dt = 1.0 / hours_in_year;
    const double sqrt_dt = sqrt(dt);

    int T1_hour = static_cast<int>(T1 * hours_in_year);
    int T2_hour = static_cast<int>(T2 * hours_in_year);
    int kontrakts_timer = T2_hour - T1_hour;

    uniform_real_distribution<> p_dist(0.0, 1.0);
    normal_distribution<> N01(0.0, 1.0);
    normal_distribution<> jump_size_dist_P(jump_mean_P, jump_std);
    
    double total_mc_sum = 0.0;
    double jump_probability = lambda_P * dt; 

    for (int sim = 0; sim < mc_simulations; sim++) {
        double X_MC = X0;
        double Y_MC = Y0;
        double sum_spot_this_bane = 0.0;

        for (int i = 0; i < hours_in_year; i++) {
            double current_time = i * dt;

            // Oppdatering av kontinuerlig del (X)
            X_MC += alpha * (mu_P - X_MC) * dt + sigma * sqrt_dt * N01(gen);
            
            // Oppdatering av hopp-del (Y)
            double total_jump_effect = 0.0;
            if (p_dist(gen) < jump_probability) {
                total_jump_effect = jump_size_dist_P(gen);
            }
            Y_MC += beta * (zeta - Y_MC) * dt + gamma * total_jump_effect;

            if (i >= T1_hour && i < T2_hour) { 
                sum_spot_this_bane += (seasonal(current_time) + X_MC + Y_MC);
            }
        }
        total_mc_sum += (sum_spot_this_bane / kontrakts_timer);
    }
    
    return total_mc_sum / mc_simulations;
}


int main() {
    // Tid i årsfraksjoner
    double T = 1.0;                  
    int hours_in_year = 365 * 24;    
    double dt = T / hours_in_year;   
    double sqrt_dt = sqrt(dt);
    
    // OU processen X
    double alpha       = 50.0;  // Mean-reversion hastighet (hvor raskt prisen søker mot snittet)
    double mu_P        = 0.0;   // Langsiktig fysisk snittverdi for hverdagsstøyen
    double sigma       = 30.0;  // Volatilitet (bestemmer hvor nervøse de daglige svingningene er)

    // Hopp del Y
    double beta        = 100.0; // Dempingshastighet (hvor fort et akutt prissjokk dør ut)
    double zeta        = 0.0;   // Langsiktig snittverdi som hopp-komponenten dør ut mot
    double gamma       = 1.0;   // Skaleringsfaktor for de innkommende hoppene

    // CPP params
    double lambda_P    = 15.0;  // Hopp-intensitet (forventet antall prissjokk per år)
    double jump_mean_P = 30.0;  // Forventet størrelse på et prissjokk (snitt i EUR/MWh)
    double jump_std    = 10.0;  // Standardavvik på hoppstørrelsen (variasjonen på sjokkene)


    // Felles startverdier ved t = 0
    double X0 = 0.0;
    double Y0 = 0.0;
    double X = X0, Y = Y0;

    // Periode for prissjekk (f.eks. andre halvdel av året)
    double T1 = 0.4;    
    double T2 = 0.9;   
    
    int T1_hour = static_cast<int>(T1 * hours_in_year);
    int T2_hour = static_cast<int>(T2 * hours_in_year);
    int kontrakts_timer = T2_hour - T1_hour;
    
    double sum_realized_spot_in_period = 0.0;

    // Sette opp tilfeldighets-generator og fordelinger for SDE-en
    mt19937 gen(42);
    normal_distribution<> N01(0.0, 1.0);
    poisson_distribution<> poisson_dist_P(lambda_P * dt);
    normal_distribution<> jump_size_dist_P(jump_mean_P, jump_std);

    ofstream csvFile("strompris_simulering.csv");
    if (!csvFile.is_open()) {
        cerr << "Feil: Kunne ikke opprette filen!" << endl;
        return 1;
    }

    csvFile << "# T1=" << T1 << "\n";
    csvFile << "# T2=" << T2 << "\n";


    csvFile << "Hour,Time_Days,Seasonal,OU_Continuous,OU_Jump,Total_Price,Expected_Price_P\n";



    // HOVEDLØKKE: Generer ÉN fysisk bane og skriv til fil

    for (int i = 0; i < hours_in_year; i++) {
        double current_time = i * dt;

        double Z_brownian = N01(gen);
        X = X + alpha * (mu_P - X) * dt + sigma * sqrt_dt * Z_brownian;

        int num_jumps = poisson_dist_P(gen);
        double total_jump_effect = 0.0;
        for (int j = 0; j < num_jumps; j++) {
            total_jump_effect += jump_size_dist_P(gen);
        }
        Y = Y + beta * (zeta - Y) * dt + gamma * total_jump_effect;

        double L = seasonal(current_time);
        double S = L + X + Y;

        // Statistisk forventning på timen (for visuell sjekk i Python)
        double E_Xt = X0 * exp(-alpha * current_time) + mu_P * (1.0 - exp(-alpha * current_time));
        double E_Yt = Y0 * exp(-beta * current_time) + ((lambda_P * jump_mean_P) / beta) * (1.0 - exp(-beta * current_time));
        double expected_price_hour = L + E_Xt + E_Yt;

        if (i >= T1_hour && i < T2_hour) {
            sum_realized_spot_in_period += S;
        }

        csvFile << (i + 1) << ","
                << (current_time * 365.0) << ","
                << L << ","
                << X << ","
                << Y << ","
                << S << ","
                << expected_price_hour << "\n";
    }

    csvFile.close(); 

    // Beregn nøyaktig teoretisk forventet snittpris fra SDE-formelen
    double teoretisk_snittpris = calculate_analytical_expected_price(
        T1, T2, 
        X0, Y0, 
        alpha, mu_P, 
        beta, lambda_P, jump_mean_P
    );

    // Snitt for den ene simulerte enkeltbanen
    double realisert_snitt = sum_realized_spot_in_period / kontrakts_timer;

    // Kjør Monte Carlo for å finne det numeriske snittet av banene
    int mc_simulations = 10000;
    cout << "Monte Carlo med " << mc_simulations << " baner direkte fra SDE-en..." << endl;
    
    
    double mc_snittpris = run_monte_carlo(
        mc_simulations, T1, T2, 
        X0, Y0,
        alpha, mu_P, sigma,
        beta, zeta, gamma,
        lambda_P, jump_mean_P, jump_std,
        gen
    );

    cout << fixed << setprecision(4);
    cout << "\n=========================================================\n";
    cout << "FORVENTET SNITTPRIS FRA TIME " << T1_hour << " TIL " << T2_hour << " (aar " << T1 << " til " << T2 << ")\n";
    cout << "=========================================================\n\n";
    cout << "1. Eksakt analytisk forventning fra SDE:          " << teoretisk_snittpris << " EUR/MWh\n";
    cout << "   Det matematiske fasitsvaret paa hva snittet skal bli\n";
    cout << "---------------------------------------------------------\n";
    cout << "2. Realisert bane:                  " << realisert_snitt << " EUR/MWh\n";
    cout << "   -> Avvik fra fasit (kun en tilfeldig tidslinje):   " << (realisert_snitt - teoretisk_snittpris) << " EUR/MWh\n";
    cout << "---------------------------------------------------------\n";
    cout << "3. MOnte carlo snitt av" << mc_simulations << " baner:                 " << mc_snittpris << " EUR/MWh\n";
    cout << "   -> Avvik fra fasit (Law of large numbers):  " << (mc_snittpris - teoretisk_snittpris) << " EUR/MWh\n";
    cout << "=========================================================\n";

    return 0;
}