# Final Slideshow notes:

*this will be what I will present for my final slideshow*

title: </br> my </body>
- talk abt my goal 
- talk abt my research & learning computer graphics
- learning c++, how objs are made, why this matters
- why not processing/java 



// breaking down my code

int main() {
    std::ifstream inFile("input.obj");
    std::ofstream outFile("output.obj");

    if (!inFile.is_open() || !outFile.is_open()) {
        std::cerr << "Error opening files.\n";
        return 1;
    }

    std::string line;
    while (std::getline(inFile, line)) {
        // Check if the line starts with "v " (vertex position)
        if (line.rfind("v ", 0) == 0) {
            std::istringstream iss(line);
            std::string prefix;
            double x, y, z;
            
            if (iss >> prefix >> x >> y >> z) {
                // Example modification: scale vertices by 2.0
                outFile << "v " << (x * 2.0) << " " << (y * 2.0) << " " << (z * 2.0) << "\n";
                continue;
            }
        }
        // Write all other lines (f, vn, vt, comments) unchanged
        outFile << line << "\n";
    }

    return 0;
}