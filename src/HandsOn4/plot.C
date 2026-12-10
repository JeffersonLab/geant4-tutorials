#include <TCanvas.h>
#include <TError.h>
#include <TFile.h>
#include <TH1.h>

void plot(const char* filename = "Tutorial.root", const char* output = "")
{
    TFile file(filename, "READ");
    if (file.IsZombie()) {
        Error("plot", "Cannot open %s", filename);
        return;
    }
    const char* names[] = {"Chamber1", "Chamber2", "Chamber1_XY", "Chamber2_XY"};
    TH1* histograms[4] = {};
    for (int i = 0; i < 4; ++i) {
        histograms[i] = dynamic_cast<TH1*>(file.Get(names[i]));
        if (!histograms[i]) {
            Error("plot", "Histogram %s is missing from %s", names[i], filename);
            return;
        }
    }
    auto* canvas = new TCanvas();
    canvas->Divide(2, 2);
    for (int i = 0; i < 4; ++i) {
        canvas->cd(i + 1);
        histograms[i]->SetDirectory(nullptr); // keep plots alive after the file closes
        histograms[i]->Draw(i < 2 ? "HIST" : "COLZ");
    }
    canvas->Update();
    if (output[0]) canvas->SaveAs(output);
}
