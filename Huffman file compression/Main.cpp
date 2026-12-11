#include <stdio.h>
#include <stdlib.h>
#include <new>
#include <string.h>
#include <time.h>
#include <cstring>

// Huffman File Compression
// by Mariam Mohamed Adel
//
// Compresses and decompresses any file (text, images, anything) with Huffman coding,
// using my own frequency table, priority queue and Huffman tree, with a live progress bar and ETA.
//
// Usage:
//   -c <input> <output>   compress,   e.g.  -c input.txt input.txt.ece2103
//   -d <input> <output>   decompress, e.g.  -d input.txt.ece2103 restored.txt
//   -b <size>             buffer size in bytes (default 8192), e.g. -b 8192
//


class FrequencyTable
{
    //unsigned int means variable holds non negative values, better for frequency 
    unsigned int* frequency; //array to store frequency of each byte 256
    int bufferSize; //how many bytes to read at once

public:
    // Constructor with default buffer size
    FrequencyTable(int buffersize = 8192)
    {
        bufferSize = buffersize;
        frequency = new unsigned int[256];
        for (int i = 0; i < 256; i++) //Allocates memory for the frequency array(in the heap).
        {
            frequency[i] = 0; // Initialize frequency to 0
        }

    }

    //destructor
    ~FrequencyTable()
    {
        delete[] frequency; //deletes the frequency array
    }

    bool buildfrequency(const char* filename)
    {
        FILE* file = fopen(filename, "rb"); //opens file in binary (read binary rb)
        if (!file)
        {
            printf("There was an error opening file: %s\n", filename);
            return false;
        }

        unsigned char* buffer = new(std::nothrow) unsigned char[bufferSize]; //buffer to read multiple bytes at once
        if (!buffer)
        {
            printf("Buffer allocation failed\n");
            fclose(file);
            return false;
        }


        //progress tracker and ETA
        fseek(file, 0, SEEK_END);// go to end of file
        long totalBytes = ftell(file);// total size
        rewind(file);// back to start
        long totalbytesRead = 0;
        clock_t startTime = clock();// start time


        size_t bytesRead; // Variable to store the number of bytes read in each fread call

        while ((bytesRead = fread(buffer, 1, bufferSize, file)) > 0)//counts frequency of each byte
        {
            for (size_t i = 0; i < bytesRead; ++i)
                frequency[buffer[i]]++; // Increment the frequency of the byte read

            //update progress tracker and ETA
            totalbytesRead += bytesRead;

            if (totalbytesRead % 8192 == 0 || totalbytesRead == totalBytes)
            {
                float P = (totalbytesRead * 100.0f) / totalBytes;
                float elapsed = (float)(clock() - startTime) / CLOCKS_PER_SEC;
                float ETA = (P > 0) ? (elapsed / (P / 100.0f)) - elapsed : 0;

                printf("\rProgress: %.1f%% | ETA: %.1f sec", P, ETA);
                fflush(stdout); // force print immediately
            }
        }
        printf("\rProgress: 100.0%% | ETA: 0.0 sec\n");

        delete[] buffer;
        fclose(file);
        return true;
    }

    unsigned int getFreq(int byteValue)
    {
        return frequency[byteValue];
    }
};

class HuffmanNode
{
public:
    unsigned char byte; //character
    unsigned int freq; //its frequency in file
    HuffmanNode* left; //left child
    HuffmanNode* right; //right child

    // Constructor for leaf node 
    HuffmanNode(unsigned char b, unsigned int f)
    {
        byte = b;
        freq = f;
        left = right = NULL; //no children for leaf nodes
    }

    // Constructor for internal (non-leaf) nodes
    HuffmanNode(HuffmanNode* l, HuffmanNode* r)
    {
        // Combines two nodes into one
        byte = 0; // Internal nodes do not hold a byte value
        freq = l->freq + r->freq; // Frequency is the sum of the two children's frequencies
        left = l;
        right = r;
        //points to child nodes merging
    }
};

class PriorityQueue
{
    //using linked lists 
    struct Node
    {
        HuffmanNode* data;
        Node* next;

        Node(HuffmanNode* h)
        {
            data = h;
            next = NULL;
        }
    };

    Node* head;

public:

    // Constructor 
    PriorityQueue()
    {
        head = NULL;
    }

    // Destructor to clean up to avoid memory leaks
    ~PriorityQueue()
    {
        while (head)
        {
            Node* tmp = head;
            head = head->next;
            delete tmp->data; // Also delete the HuffmanNode
            delete tmp;
        }
    }

    void insertSorted(HuffmanNode* hNode)
    {
        Node* newNode = new Node(hNode);
        if (!head || hNode->freq < head->data->freq)
        {
            newNode->next = head;
            head = newNode;
            return;
        }

        Node* current = head;
        while (current->next && current->next->data->freq <= hNode->freq)
        {
            current = current->next;
        }

        newNode->next = current->next;
        current->next = newNode;
    }

    HuffmanNode* popMin() //removes the node with the smallest frequency (first in the list)
    {
        if (!head) return NULL;
        Node* tmp = head;
        head = head->next;
        HuffmanNode* result = tmp->data;
        delete tmp;
        return result;
    }

    bool isEmpty()
    {
        return head == NULL;
    }

    int size() //counts the number of nodes in queue
    {
        int count = 0;
        Node* temp = head;
        while (temp) {
            count++;
            temp = temp->next;
        }
        return count;
    }
};

// Building the Huffman tree from the frequency table using  priority queue
//most frequent bytes get shorter codes,wel 3aks
HuffmanNode* buildHuffmantree(FrequencyTable* freqTable)
{
    PriorityQueue* queue = new PriorityQueue();//empty priority queue stores HuffmanNode pointers in order by frequency.

    // Create  leaf node for each non-zero frequency byte
    for (int i = 0; i < 256; i++)
    {
        unsigned int freq = freqTable->getFreq(i);
        if (freq > 0)
        {
            HuffmanNode* node = new HuffmanNode((unsigned char)i, freq);
            queue->insertSorted(node);
        }
    }

    //Combine nodes until one remains
    while (queue->size() > 1)
    {
        HuffmanNode* left = queue->popMin();
        HuffmanNode* right = queue->popMin();
        HuffmanNode* merged = new HuffmanNode(left, right);
        queue->insertSorted(merged);
        // until one node remains, the root
    }

    HuffmanNode* root = queue->popMin();
    delete queue; // Clean up

    return root;
}

// Generates Huffman codes by going through each element of the Huffman tree building a binary code for each byte/char
void binarycodes(HuffmanNode* root, char* path, int depth, char* codetable[256])
{
    if (!root) return; //if root is null, return to avoid crashing when tree is incomplete

    if (root->left == NULL && root->right == NULL)// check if its a leaf node 
    {
        path[depth] = '\0'; //make the string end right
        codetable[root->byte] = new char[depth + 1]; // Allocate memory for the code string

        for (int i = 0; i <= depth; i++)
        {
            codetable[root->byte][i] = path[i]; //copy code
        }
        return;
    }

    // go through left (append '0')
    path[depth] = '0';
    binarycodes(root->left, path, depth + 1, codetable);

    // go through right (append '1')
    path[depth] = '1';
    binarycodes(root->right, path, depth + 1, codetable);
}

//we're using metadata to store the frequency table in the compressed file to be able to decompress later
bool compression(const char* inputFile, const char* outputFile, FrequencyTable* freqTable, char* codetable[256], int bufferSize)
{
    FILE* in = fopen(inputFile, "rb");//open input file in binary read mode
    if (!in)
    {
        printf("There was an error opening input file: %s\n", inputFile);
        return false;
    }

    FILE* out = fopen(outputFile, "wb");//open output file in binary write mode
    if (!out)
    {
        printf("There was an error creating output file: %s\n", outputFile);
        fclose(in);
        return false;
    }

    //write frequency table (metadata for decompression)
    for (int i = 0; i < 256; i++)
    {
        unsigned int freq = freqTable->getFreq(i);//get freqyency from frequency table
        fwrite(&freq, sizeof(unsigned int), 1, out); //write frequency in output file
    }

    //each frequency takes 4 bytes (unsigned int), so the metadata size is 256 *4 = 1024 bytes
    // metadata helps rebuild the Huffman tree during decompression

    //compress actual data 
    unsigned char* buffer = new(std::nothrow) unsigned char[bufferSize];///buffer to read multiple bytes at once
    if (!buffer)
    {
        fclose(in);
        fclose(out);
        return false;
    }

    unsigned char outByte = 0; //holds bit by bite till byte is completed (8-bit)
    int bitCount = 0; //how many bits are in outByte so far
    size_t bytesRead; //how many bytes were read 

    while ((bytesRead = fread(buffer, 1, bufferSize, in)) > 0) //read bytes(bufferSize) from input file into buffer
    {
        for (size_t i = 0; i < bytesRead; i++)
        {
            const char* code = codetable[buffer[i]]; //get huffman code for each byte
            if (!code)
            {
                delete[] buffer;
                fclose(in);
                fclose(out);
                return false;
            }

            for (int j = 0; code[j] != '\0'; j++) //write bits in output file
            {
                outByte = (outByte << 1) | (code[j] == '1' ? 1 : 0);//converts '1' -> 1 and '0' -> 0, shifts current bits by 1 to the left
                bitCount++;//adds a bit at the end

                if (bitCount == 8) //when byte is complete (8-bits)
                {
                    fwrite(&outByte, 1, 1, out);
                    //reset
                    outByte = 0;
                    bitCount = 0;
                }
            }
        }


    }

    if (bitCount > 0) //less than 8 bits, not a complete byte
    {
        outByte <<= (8 - bitCount);//add zeros 
        fwrite(&outByte, 1, 1, out);
    }

    //clean up and close files
    delete[] buffer;
    fclose(in);
    fclose(out);
    printf("Compression is completed\n");
    return true;
}

//read bit at a time from compressed file as huffman codes are stored bit by bit
// for decompression to go through the Huffman tree correctly 
int readbits(FILE* file, unsigned char* currentByte, int* bitPosition) //bitPosition is a pointer to an index of next bit to read 0-7 in byte
{//currentByte: current byte being read 
    if (*bitPosition >= 8) //read all bits?
    {
        //read new byte
        if (fread(currentByte, 1, 1, file) != 1)
        {
            return -1;  // End of file
        }
        //reset
        *bitPosition = 0;
    }

    // get bit at current position  
    int bit = (*currentByte >> (7 - *bitPosition)) & 1;//shift the wanted bit to the rightmost position 
    (*bitPosition)++;//next bit
    return bit;
}


bool decompression(const char* inputFile, const char* outputFile, int bufferSize = 8192)
{
    //reconstruct the huffman tree
    //read compressed bits
    //deacompress them into output file

    FILE* in = fopen(inputFile, "rb");// open the conpressed file in binary read mode
    if (!in)
    {
        printf("There was an error opening the compressed file: %s\n", inputFile);
        return false;
    }

    //setting up ETA and progress tracker
    fseek(in, 0, SEEK_END);// go to end of file
    long totalBytes = ftell(in);// total size
    rewind(in);// back to start
    long bytesProcessed = 0;
    clock_t startTime = clock();// start time


    // Calculate metadata size (256 frequencies * 4 bytes each)
    const long metadataSize = 256 * sizeof(unsigned int);
    long compressedDataSize = totalBytes - metadataSize;

    //read metadata (frequency table) from compressed file
    //needed to rebuild huffman tree used to compress
    unsigned int frequencies[256];
    for (int i = 0; i < 256; i++)
    {
        if (fread(&frequencies[i], sizeof(unsigned int), 1, in) != 1)
        {
            printf("There was an error reading metadata\n");
            fclose(in);
            return false;
        }
        bytesProcessed += sizeof(unsigned int);
    }

    // rebuild Huffman tree from metadata  
    PriorityQueue* queue = new PriorityQueue();

    for (int i = 0; i < 256; i++)
    {
        if (frequencies[i] > 0)
        {
            HuffmanNode* node = new HuffmanNode((unsigned char)i, frequencies[i]);//create huffman node for each byte
            queue->insertSorted(node);//add to priority queue
        }
    }

    // build tree same way as compression
    while (queue->size() > 1)
    {
        HuffmanNode* left = queue->popMin();
        HuffmanNode* right = queue->popMin();
        HuffmanNode* combined = new HuffmanNode(left, right);
        queue->insertSorted(combined);
    }

    HuffmanNode* root = queue->popMin();
    delete queue;

    if (!root)
    {
        // empty original file: nothing to decode, so just create an empty output file
        FILE* empty = fopen(outputFile, "wb");
        if (empty) fclose(empty);
        fclose(in);
        return empty != NULL;
    }

    // only one distinct byte (e.g. "aaaa"): the tree is a single leaf with no bits to read,
    // so write that byte as many times as its frequency says
    if (root->left == NULL && root->right == NULL)
    {
        FILE* single = fopen(outputFile, "wb");
        if (!single)
        {
            fclose(in);
            return false;
        }
        for (unsigned int i = 0; i < root->freq; i++) fputc(root->byte, single);
        fclose(single);
        fclose(in);
        delete root;
        printf("Decompression completed\n");
        return true;
    }

    //open an output file
    FILE* out = fopen(outputFile, "wb");
    if (!out)
    {
        printf("There was an error creating output file: %s\n", outputFile);
        fclose(in);
        return false;
    }

    // decode compressed data
    unsigned char* buffer = new(std::nothrow) unsigned char[bufferSize];//allocate buffer to hold decoded characters
    if (!buffer)
    {
        fclose(in);
        fclose(out);
        return false;
    }

    size_t bufferPos = 0;//counter for position of next decoded character in output buffer
    HuffmanNode* currentNode = root;// pointer moves through tree
    unsigned char currentByte = 0; //current byte being read from compressed file
    int bitPosition = 8;  // which bit you are reading in currentByte (0-7)
    int bit;//current bit value 0 or 1
    size_t decodedBytes = 0;//how many bytes have been decoded

    while (decodedBytes < root->freq && (bit = readbits(in, &currentByte, &bitPosition)) != -1) // root->freq = original file size
    {//reads a bit at a time using readbits function moving through huffman tree
        if (bitPosition == 1) bytesProcessed++; // a new compressed byte was just read (count bytes, not bits)

        //update progress tracker and ETA - only for compressed data portion
        if (bitPosition == 1 && (bytesProcessed % 8192 == 0 || bytesProcessed == totalBytes))
        {
            // Calculate progress based on compressed data only (after metadata)
            float P = ((bytesProcessed - metadataSize) * 100.0f) / compressedDataSize;
            P = (P < 0) ? 0 : (P > 100) ? 100 : P; // Clamp between 0-100
            float elapsed = (float)(clock() - startTime) / CLOCKS_PER_SEC;
            float ETA = (P > 0) ? (elapsed / (P / 100.0f)) - elapsed : 0;

            printf("\rProgress: %.1f%% | ETA: %.1f sec", P, ETA);
            fflush(stdout); // force print immediately
        }

        if (bit == 0)
        {
            currentNode = currentNode->left;
        }
        else //1
        {
            currentNode = currentNode->right;
        }

        //reached a leaf node?
        if (currentNode && currentNode->left == NULL && currentNode->right == NULL)
        {
            //character is decoded
            buffer[bufferPos++] = currentNode->byte;//store in output buffer
            decodedBytes++;

            //buffer when full, write in output file
            if (bufferPos == bufferSize)
            {
                fwrite(buffer, 1, bufferPos, out);
                bufferPos = 0;
            }

            //reset root for next character
            currentNode = root;
        }
    }
    printf("\rProgress: 100.0%% | ETA: 0.0 sec\n");

    //write remaining decoded data
    if (bufferPos > 0)
    {
        fwrite(buffer, 1, bufferPos, out);
    }

    //clean up memory and close files
    delete[] buffer;
    fclose(in);
    fclose(out);

    printf("Decompression completed\n");
    return true;
}


int main(int argc, char* argv[])
{
    int bufferSize = 8192; //default
    bool compress = false;
    bool decompress = false;
    char inputFile[256] = "";
    char outputFile[256] = "";

    // No arguments - show help
    if (argc == 1)
    {
        printf("Huffman File Compression: error\n");
        return 0;
    }

    //scans command line arguments
    for (int i = 1; i < argc; i++)
    {
        //compression
        if (strcmp(argv[i], "-c") == 0)
        {
            compress = true;
            if (i + 2 < argc)
            {
                strcpy(inputFile, argv[i + 1]);
                strcpy(outputFile, argv[i + 2]);
                i += 2;
            }
        }
        //decompression
        else if (strcmp(argv[i], "-d") == 0)
        {
            decompress = true;
            if (i + 2 < argc)
            {
                strcpy(inputFile, argv[i + 1]);
                strcpy(outputFile, argv[i + 2]);
                i += 2;
            }
        }
        //set buffer size
        else if (strcmp(argv[i], "-b") == 0)
        {
            if (i + 1 < argc)
            {
                bufferSize = atoi(argv[i + 1]);
                printf("Buffer size set to: %d\n", bufferSize);
                i++;
            }
        }
    }

    //checks
    if ((compress || decompress) && (strlen(inputFile) == 0 || strlen(outputFile) == 0))
    {
        printf("OHHH! I need input and output files\n");
        return 1;
    }


    //compress
    if (compress)
    {
        FrequencyTable* freqTable = new FrequencyTable(bufferSize); //create frequency object with buffer size

        if (freqTable->buildfrequency(inputFile))
        {
            HuffmanNode* root = buildHuffmantree(freqTable);

            // Generate Huffman codes from the tree
            char* codetable[256] = { nullptr }; // array to store huffman codes for each byte, initialize all to null
            char path[256]; // temp array holds the current binary code path

            binarycodes(root, path, 0, codetable);

            // Use the compression function with metadata
            compression(inputFile, outputFile, freqTable, codetable, bufferSize);

            for (int i = 0; i < 256; i++)//clean up codeTable memory preventing memory leaks
            {
                delete[] codetable[i];
            }
        }
        else
        {
            printf("Couldn't read file\n");
        }

        delete freqTable;
    }

    //decompress
    if (decompress)
    {
        decompression(inputFile, outputFile, bufferSize);
    }


    return 0;
}