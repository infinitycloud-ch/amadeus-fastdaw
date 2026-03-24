#include "LoopDatabase.h"

namespace FastDAW {

LoopDatabase::LoopDatabase()
{
    initialize();
}

LoopDatabase::~LoopDatabase() = default;

juce::File LoopDatabase::getStorageFile()
{
    // Store in user's Application Support folder
    auto appDataDir = juce::File::getSpecialLocation(
        juce::File::userApplicationDataDirectory)
        .getChildFile("FastDAW");

    if (!appDataDir.exists())
        appDataDir.createDirectory();

    return appDataDir.getChildFile("loops.json");
}

bool LoopDatabase::initialize()
{
    databaseFile = getStorageFile();

    // Create empty storage if doesn't exist
    if (!databaseFile.exists())
    {
        juce::var emptyData = juce::var(juce::Array<juce::var>());
        saveStorage(emptyData);
        DBG("LoopDatabase: Created new storage at " + databaseFile.getFullPathName());
    }
    else
    {
        DBG("LoopDatabase: Loaded existing storage from " + databaseFile.getFullPathName());
    }

    return true;
}

juce::var LoopDatabase::loadStorage()
{
    if (!databaseFile.exists())
        return juce::var(juce::Array<juce::var>());

    auto json = databaseFile.loadFileAsString();
    auto result = juce::JSON::parse(json);

    if (result.isArray())
        return result;

    return juce::var(juce::Array<juce::var>());
}

bool LoopDatabase::saveStorage(const juce::var& data)
{
    auto json = juce::JSON::toString(data, true);
    return databaseFile.replaceWithText(json);
}

int64_t LoopDatabase::saveLoop(const LoopRecord& record)
{
    auto storage = loadStorage();
    auto* loops = storage.getArray();
    if (!loops)
        return -1;

    // Generate new ID
    int64_t maxId = 0;
    for (const auto& loop : *loops)
    {
        int64_t id = static_cast<int64_t>(loop.getProperty("id", 0));
        if (id > maxId)
            maxId = id;
    }
    int64_t newId = maxId + 1;

    // Create record object
    auto* obj = new juce::DynamicObject();
    obj->setProperty("id", newId);
    obj->setProperty("trackIndex", record.trackIndex);
    obj->setProperty("cellIndex", record.cellIndex);
    obj->setProperty("timestamp", record.timestamp);
    obj->setProperty("tempo", record.tempo);
    obj->setProperty("lengthBars", record.lengthBars);
    obj->setProperty("quantization", record.quantization);
    obj->setProperty("instrumentName", record.instrumentName);

    // Encode MIDI data as base64
    juce::String midiBase64 = juce::Base64::toBase64(
        record.midiData.getData(), record.midiData.getSize());
    obj->setProperty("midiData", midiBase64);

    loops->add(juce::var(obj));

    if (saveStorage(storage))
    {
        DBG("LoopDatabase: Saved loop ID=" + juce::String(newId) +
            " track=" + juce::String(record.trackIndex) +
            " cell=" + juce::String(record.cellIndex));
        return newId;
    }

    return -1;
}

std::vector<LoopRecord> LoopDatabase::getAllLoops()
{
    std::vector<LoopRecord> result;
    auto storage = loadStorage();
    auto* loops = storage.getArray();
    if (!loops)
        return result;

    for (const auto& loop : *loops)
    {
        LoopRecord record;
        record.id = static_cast<int64_t>(loop.getProperty("id", 0));
        record.trackIndex = static_cast<int>(loop.getProperty("trackIndex", 0));
        record.cellIndex = static_cast<int>(loop.getProperty("cellIndex", 0));
        record.timestamp = loop.getProperty("timestamp", "").toString();
        record.tempo = static_cast<double>(loop.getProperty("tempo", 120.0));
        record.lengthBars = static_cast<int>(loop.getProperty("lengthBars", 4));
        record.quantization = static_cast<int>(loop.getProperty("quantization", 16));
        record.instrumentName = loop.getProperty("instrumentName", "").toString();

        // Decode MIDI data from base64
        juce::String midiBase64 = loop.getProperty("midiData", "").toString();
        juce::MemoryOutputStream mos;
        juce::Base64::convertFromBase64(mos, midiBase64);
        record.midiData.append(mos.getData(), mos.getDataSize());

        result.push_back(record);
    }

    // Sort by ID descending (most recent first)
    std::sort(result.begin(), result.end(),
        [](const LoopRecord& a, const LoopRecord& b) { return a.id > b.id; });

    return result;
}

std::vector<LoopRecord> LoopDatabase::getLoopsForTrack(int trackIndex)
{
    auto all = getAllLoops();
    std::vector<LoopRecord> result;

    for (const auto& loop : all)
    {
        if (loop.trackIndex == trackIndex)
            result.push_back(loop);
    }

    return result;
}

std::vector<LoopRecord> LoopDatabase::getLoopsForCell(int trackIndex, int cellIndex)
{
    auto all = getAllLoops();
    std::vector<LoopRecord> result;

    for (const auto& loop : all)
    {
        if (loop.trackIndex == trackIndex && loop.cellIndex == cellIndex)
            result.push_back(loop);
    }

    return result;
}

bool LoopDatabase::deleteLoop(int64_t id)
{
    auto storage = loadStorage();
    auto* loops = storage.getArray();
    if (!loops)
        return false;

    for (int i = 0; i < loops->size(); ++i)
    {
        int64_t loopId = static_cast<int64_t>((*loops)[i].getProperty("id", 0));
        if (loopId == id)
        {
            loops->remove(i);
            saveStorage(storage);
            DBG("LoopDatabase: Deleted loop ID=" + juce::String(id));
            return true;
        }
    }

    return false;
}

// === MIDI Serialization ===

juce::MemoryBlock LoopDatabase::serializeMidiBuffer(const juce::MidiBuffer& buffer,
                                                     double tempo,
                                                     double sampleRate)
{
    juce::MemoryBlock block;
    juce::MemoryOutputStream mos(block, false);

    // Write header
    mos.writeDouble(tempo);
    mos.writeDouble(sampleRate);
    mos.writeInt(buffer.getNumEvents());

    // Write each event
    for (const auto metadata : buffer)
    {
        mos.writeInt(metadata.samplePosition);
        mos.writeInt(metadata.numBytes);
        mos.write(metadata.data, static_cast<size_t>(metadata.numBytes));
    }

    return block;
}

juce::MidiBuffer LoopDatabase::deserializeMidiBuffer(const juce::MemoryBlock& data,
                                                      double /*tempo*/,
                                                      double /*sampleRate*/)
{
    juce::MidiBuffer buffer;
    juce::MemoryInputStream mis(data, false);

    if (data.getSize() == 0)
        return buffer;

    // Read header
    /*double storedTempo =*/ mis.readDouble();
    /*double storedSampleRate =*/ mis.readDouble();
    int numEvents = mis.readInt();

    // Read events
    for (int i = 0; i < numEvents && !mis.isExhausted(); ++i)
    {
        int samplePos = mis.readInt();
        int numBytes = mis.readInt();

        if (numBytes > 0 && numBytes < 256)
        {
            juce::uint8 bytes[256];
            mis.read(bytes, numBytes);
            buffer.addEvent(juce::MidiMessage(bytes, numBytes), samplePos);
        }
    }

    return buffer;
}

// === MIDI Export ===

bool LoopDatabase::exportToMidiFile(const LoopRecord& record, const juce::File& file)
{
    // Deserialize MIDI data
    auto buffer = deserializeMidiBuffer(record.midiData, record.tempo, 48000.0);

    return exportMidiBufferToFile(buffer, record.tempo, 48000.0, record.lengthBars, file);
}

bool LoopDatabase::exportMidiBufferToFile(const juce::MidiBuffer& buffer,
                                           double tempo,
                                           double sampleRate,
                                           int lengthBars,
                                           const juce::File& file)
{
    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(480);  // Standard MIDI resolution

    juce::MidiMessageSequence sequence;

    // Add tempo event at start
    auto tempoEvent = juce::MidiMessage::tempoMetaEvent(
        static_cast<int>(60000000.0 / tempo));  // Microseconds per beat
    sequence.addEvent(tempoEvent, 0.0);

    // Convert sample positions to ticks
    double samplesPerBeat = sampleRate * 60.0 / tempo;
    double ticksPerSample = 480.0 / samplesPerBeat;

    for (const auto metadata : buffer)
    {
        double ticks = metadata.samplePosition * ticksPerSample;
        sequence.addEvent(juce::MidiMessage(metadata.data, metadata.numBytes), ticks);
    }

    // Add end-of-track event
    double totalBeats = lengthBars * 4.0;  // 4/4 time
    double endTicks = totalBeats * 480.0;
    sequence.addEvent(juce::MidiMessage::endOfTrack(), endTicks);

    // Sort and update matched note-offs
    sequence.updateMatchedPairs();

    midiFile.addTrack(sequence);

    // Write to file
    juce::FileOutputStream fos(file);
    if (fos.openedOk())
    {
        if (midiFile.writeTo(fos))
        {
            DBG("LoopDatabase: Exported MIDI to " + file.getFullPathName());
            return true;
        }
    }

    DBG("LoopDatabase: Failed to export MIDI to " + file.getFullPathName());
    return false;
}

} // namespace FastDAW
