function [centres, weights] = plot_histogram(filename)
% Plot a fixed-bin Geant4 H1 CSV histogram in MATLAB or GNU Octave.
% Read metadata and omit underflow/overflow; no fixed header-row offsets.
    stream = fopen(filename, 'r');
    if stream < 0
        error('Cannot open %s', filename);
    end
    cleanup = onCleanup(@() fclose(stream));
    axis_spec = [];
    weights = [];
    while true
        line = fgetl(stream);
        if ~ischar(line)
            break;
        end
        if strncmp(line, '#axis fixed ', 12)
            if ~isempty(axis_spec)
                error('Expected a one-dimensional histogram');
            end
            axis_spec = sscanf(line(13:end), '%f');
        elseif ~isempty(line) && line(1) ~= '#' && ~strncmp(line, 'entries', 7)
            values = sscanf(strrep(line, ',', ' '), '%f');
            if numel(values) < 2
                error('Invalid histogram row');
            end
            weights(end + 1) = values(2);
        end
    end
    if numel(axis_spec) ~= 3 || numel(weights) ~= axis_spec(1) + 2
        error('Missing or inconsistent fixed-bin histogram metadata');
    end
    bins = axis_spec(1);
    width = (axis_spec(3) - axis_spec(2)) / bins;
    centres = axis_spec(2) + ((0:bins-1) + 0.5) * width;
    weights = weights(2:end-1);
    bar(centres, weights, 1);
    xlabel('Drift-chamber hits per event');
    ylabel('Events (sum of weights)');
end
