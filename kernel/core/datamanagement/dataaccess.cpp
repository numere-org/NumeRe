/*****************************************************************************
    NumeRe: Framework fuer Numerische Rechnungen
    Copyright (C) 2018  Erik Haenel et al.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
******************************************************************************/

#include "dataaccess.hpp"
#include "../utils/tools.hpp"
#include "../../kernel.hpp"
#include <vector>


/////////////////////////////////////////////////
/// \brief DataAccessParser default constructor.
/////////////////////////////////////////////////
DataAccessParser::DataAccessParser()
{
    //
}


/////////////////////////////////////////////////
/// \brief DataAccessParser constructor. This
/// function will parse the passed command string
/// into the first found data access and
/// determine, whether it is a cluster and
/// calculate the corresponding index set.
///
/// \param sCommand StringView
/// \param isAssignment bool
/// \param isLocal bool
///
/////////////////////////////////////////////////
DataAccessParser::DataAccessParser(StringView sCommand, bool isAssignment, bool isLocal)
{
    size_t pos = std::string::npos;
    bIsCluster = false;

    // Get a pointer to the current kernel instance
    NumeReKernel* instance = NumeReKernel::getInstance();

    // Do only something, if the instance is valid
    if (instance)
    {
        // Examine the whole command line
        for (size_t i = 0; i < sCommand.length(); i++)
        {
            // Is this a possible character start
            // for a data object identifier?
            if (pos == std::string::npos && (sCommand[i] == '_' || isalpha(sCommand[i])))
                pos = i;

            // Is a possible start character available
            // and the current character is not part of a
            // valid object identifier character set?
            if (pos != std::string::npos && sCommand[i] != '_' && sCommand[i] != '~' && !isalnum(sCommand[i]))
            {
                // If the current character is an opening parenthesis
                // or an opening brace, parse the identified data
                // access, otherwise simply reset the possible starting
                // character
                if (sCommand[i] == '(')
                {
                    // This is a usual table
                    sDataObject = sCommand.subview(pos, i - pos).to_string();

                    // Ensure that the table exists
                    if (!instance->getMemoryManager().isTable(sDataObject))
                    {
                        sDataObject.clear();
                        pos = std::string::npos;
                        continue;
                    }

                    if (isLocal)
                    {
                        // Calculate the indices. Has to use a copy of the parser
                        mu::Parser p = instance->getParser();
                        ::getIndices(sCommand.subview(pos), idx, p, instance->getMemoryManager(),
                                     isAssignment);
                    }
                    else
                        ::getIndices(sCommand.subview(pos), idx, instance->getParser(), instance->getMemoryManager(),
                                     isAssignment);

                    break;
                }
                else if (sCommand[i] == '{')
                {
                    // This is a cluster reference
                    sDataObject = sCommand.subview(pos, i - pos).to_string();

                    // Ensure that the cluster exists
                    if (!instance->getMemoryManager().isCluster(sDataObject))
                    {
                        sDataObject.clear();
                        pos = std::string::npos;
                        continue;
                    }

                    // Calculate the indices and switch the access
                    // to a cluster access. Has to use a copy of the parser
                    bIsCluster = true;

                    if (isLocal)
                    {
                        // Calculate the indices. Has to use a copy of the parser
                        mu::Parser p = instance->getParser();
                        ::getIndices(sCommand.subview(pos), idx, p, instance->getMemoryManager(),
                                     isAssignment);
                    }
                    else
                        ::getIndices(sCommand.subview(pos), idx, instance->getParser(), instance->getMemoryManager(),
                                     isAssignment);

                    break;
                }
                else
                    pos = std::string::npos;
            }
        }
    }

}


/////////////////////////////////////////////////
/// \brief DataAccessParser copy constructor.
///
/// \param _accessParser const DataAccessParser&
///
/////////////////////////////////////////////////
DataAccessParser::DataAccessParser(const DataAccessParser& _accessParser)
{
    sDataObject = _accessParser.sDataObject;
    idx = _accessParser.idx;
    bIsCluster = _accessParser.bIsCluster;
}


/////////////////////////////////////////////////
/// \brief Evaluates open end indices using the
/// identified data object size.
///
/// \param asMatrix bool Set to false to use the
/// first column for determining the number of
/// rows.
/// \return void
///
/////////////////////////////////////////////////
void DataAccessParser::evalIndices(bool asMatrix)
{
    MemoryManager& _data = NumeReKernel::getInstance()->getMemoryManager();

    if (idx.layer.isOpenEnd())
    {
        if (bIsCluster)
            idx.layer = VectorIndex(idx.layer.front());
        else
            idx.layer.setRange(0, _data.getTable(sDataObject).getSheets() - 1);
    }

    if (idx.col.isOpenEnd())
    {
        if (bIsCluster)
            idx.col = VectorIndex(idx.col.front());
        else
            idx.col.setRange(0, _data.getCols(idx.layer, sDataObject) - 1);
    }

    if (idx.row.isOpenEnd())
    {
        if (bIsCluster)
            idx.row.setRange(0, _data.getCluster(sDataObject).size() - 1);
        else if (asMatrix)
            idx.row.setRange(0, _data.getRows(idx.col, idx.layer, sDataObject) - 1);
        else
            idx.row.setRange(0, _data.getRows(idx.col.subidx(0, 1), idx.layer, sDataObject) - 1);
    }
}


/////////////////////////////////////////////////
/// \brief Returns a reference to the data object
/// identifier.
///
/// \return std::string&
///
/////////////////////////////////////////////////
std::string& DataAccessParser::getDataObject()
{
    return sDataObject;
}


/////////////////////////////////////////////////
/// \brief Returns a reference to the data object
/// identifier. Constant overload
///
/// \return const std::string&
///
/////////////////////////////////////////////////
const std::string& DataAccessParser::getDataObject() const
{
    return sDataObject;
}


/////////////////////////////////////////////////
/// \brief This member function returns the index
/// definitions as a human-readable string.
///
/// \return std::string
///
/////////////////////////////////////////////////
std::string DataAccessParser::getIndexString()
{
    return idx.row.to_string() + ", " + idx.col.to_string() + ", " + idx.layer.to_string();
}


/////////////////////////////////////////////////
/// \brief Returns a reference to the stored
/// indices.
///
/// \return Indices&
///
/////////////////////////////////////////////////
Indices& DataAccessParser::getIndices()
{
    return idx;
}


/////////////////////////////////////////////////
/// \brief Returns a reference to the stored
/// indices. Constant overload
///
/// \return const Indices&
///
/////////////////////////////////////////////////
const Indices& DataAccessParser::getIndices() const
{
    return idx;
}


/////////////////////////////////////////////////
/// \brief Determines, whether the data access
/// references a cluster.
///
/// \return bool
///
/////////////////////////////////////////////////
bool DataAccessParser::isCluster() const
{
    return bIsCluster;
}


/////////////////////////////////////////////////
/// \brief Determines, whether the data access
/// contains indices corresponding to a matrix
/// access.
///
/// \return bool
///
/////////////////////////////////////////////////
bool DataAccessParser::isMatrix() const
{
    return idx.col.size() > 1 && idx.row.size() > 1;
}


/////////////////////////////////////////////////
/// \brief Convenience wrapper method for the
/// global function.
///
/// \return std::vector<size_t>
///
/////////////////////////////////////////////////
std::vector<size_t> DataAccessParser::getDataGridDimensions() const
{
    return ::getDataGridDimensions(idx, sDataObject);
}




/////////////////////////////////////////////////
/// \brief Construct a DataView instance from a
/// mu::Array.
///
/// \param arr const mu::Array&
/// \param dataName const std::string&
///
/////////////////////////////////////////////////
DataView::DataView(const mu::Array& arr, const std::string& dataName) : m_array(arr), m_table(nullptr), m_dataName(dataName), m_axisCount(0)
{ }


/////////////////////////////////////////////////
/// \brief Copy constructor.
///
/// \param acc const DataAccessParser&
///
/////////////////////////////////////////////////
DataView::DataView(const DataAccessParser& acc) : m_access(acc), m_axisCount(0)
{
    m_dataName = m_access.getDataObject() + "(";
    m_table = &NumeReKernel::getInstance()->getMemoryManager().getTable(m_access.getDataObject());
}


/////////////////////////////////////////////////
/// \brief Move constructor.
///
/// \param acc const DataAccessParser&&
///
/////////////////////////////////////////////////
DataView::DataView(const DataAccessParser&& acc) : m_access(acc), m_axisCount(0)
{
    m_dataName = m_access.getDataObject() + "(";
    m_table = &NumeReKernel::getInstance()->getMemoryManager().getTable(m_access.getDataObject());
}


/////////////////////////////////////////////////
/// \brief Sort the table reference by simply
/// reordering the access index for the rows.
///
/// \return void
///
/////////////////////////////////////////////////
void DataView::sortTable()
{
    if (!isTable())
        return;

    Indices& _idx = m_access.getIndices();
    std::vector<int> index = m_table->sortElements(_idx.row, _idx.col.subidx(0, 1), _idx.layer,
                                                   "-set index internal");
    _idx.row = _idx.row.get(index);
}


/////////////////////////////////////////////////
/// \brief Returns true, if the referenced data
/// is numerically interpretable.
///
/// \return bool
///
/////////////////////////////////////////////////
bool DataView::isValueLike() const
{
    if (isTable())
        return m_table->isValueLike(m_access.getIndices().col.subidx(m_axisCount),
                                    m_access.getIndices().layer);

    // To cope with clusters, explictly calculate the common type
    mu::DataType commonType = mu::TYPE_VOID;
    m_array.getType(commonType);

    return commonType == mu::TYPE_NUMERICAL || commonType == mu::TYPE_GENERATOR;
}


/////////////////////////////////////////////////
/// \brief Returns true, if the selected columns
/// contain a datetime type.
///
/// \param cols const VectorIndex&
/// \param layers const VectorIndex&
/// \return bool
///
/////////////////////////////////////////////////
bool DataView::isDataTime(const VectorIndex& cols, const VectorIndex& layers) const
{
    if (isTable())
        return m_table->getType(m_access.getIndices().col.subidx(m_axisCount).get(cols),
                                m_access.getIndices().layer.get(layers)) == TableColumn::TYPE_DATETIME;

    mu::Array arr = get(VectorIndex(0, VectorIndex::OPEN_END), cols, layers);

    // To cope with clusters, explictly calculate the common type
    mu::DataType commonType = mu::TYPE_VOID;
    arr.getType(commonType);

    return commonType == mu::TYPE_NUMERICAL
        && arr.getCommonNumericalType() == mu::DATETIME;
}


/////////////////////////////////////////////////
/// \brief Check, whether the referenced data is
/// valid.
///
/// \return bool
///
/////////////////////////////////////////////////
bool DataView::isValid() const
{
    if (isTable())
        return NumeReKernel::getInstance()->getMemoryManager().isTable(m_access.getDataObject());

    return m_array.size() && m_array.getCommonType() != mu::TYPE_VOID;
}


/////////////////////////////////////////////////
/// \brief Get the correct axis. Returns a
/// standard generator, if no axes are available
/// or no axes have been reserved in advance.
///
/// \param axis size_t
/// \return mu::Array
///
/////////////////////////////////////////////////
mu::Array DataView::getAxis(size_t axis) const
{
    if (isTable() && axis < m_axisCount)
    {
        const Indices& _idx = m_access.getIndices();
        return m_table->read(_idx.row, _idx.col.subidx(axis, 1), _idx.layer);
    }

    return mu::Array(new mu::GeneratorValue(0, rows()-1)).makeGenerator();
}


 /////////////////////////////////////////////////
/// \brief Reserve axisCount number of axes to be
/// available. Returns true in most cases. Returns
/// false only if a table is referenced but its
/// columns do not correspond to a data grid.
///
/// \param axisCount size_t
/// \param asDataGrid bool
/// \return bool
///
/////////////////////////////////////////////////
bool DataView::reserveAxes(size_t axisCount, bool asDataGrid)
{
    if (isTable() && !m_axisCount && cols() > 1)
    {
        bool isTuple = cols() == 3 && !asDataGrid;
        size_t colGridDim = m_access.getDataGridDimensions()[1];
        bool isGrid = abs(2+(int64_t)colGridDim - (int64_t)cols()) < 0.1 * colGridDim && asDataGrid;

        if (axisCount == 1 || (axisCount == 2 && (isGrid || isTuple)))
        {
            m_axisCount = axisCount;
            return true;
        }

        return false;
    }

    return true;
}


/////////////////////////////////////////////////
/// \brief Get the element (i,j)
///
/// \param i size_t
/// \param j size_t
/// \param k size_t
/// \return mu::Value
///
/////////////////////////////////////////////////
#warning TODO (numere#1#11/05/26): Ensure that all using locations now at least about the third dimension
mu::Value DataView::get(size_t i, size_t j, size_t k) const
{
    if (isTable())
    {
        const Indices& _idx = m_access.getIndices();
        return m_table->read(_idx.row[i], _idx.col[j+m_axisCount], _idx.layer[k]);
    }

    if (k)
        return m_array.get({i, j, k});

    return m_array.get(i, j);
}


/////////////////////////////////////////////////
/// \brief Get an Array of elements
///
/// \param rows const VectorIndex&
/// \param cols const VectorIndex&
/// \param layers const VectorIndex&
/// \return mu::Array
///
/////////////////////////////////////////////////
mu::Array DataView::get(const VectorIndex& rows, const VectorIndex& cols, const VectorIndex& layers) const
{
    if (isTable())
    {
        const Indices& _idx = m_access.getIndices();
        return m_table->read(_idx.row.get(rows),
                             _idx.col.subidx(m_axisCount).get(cols),
                             _idx.layer.get(layers));
    }

    rows.setOpenEndIndex(m_array.rows()-1);
    cols.setOpenEndIndex(m_array.cols()-1);
    layers.setOpenEndIndex(m_array.layers()-1);

    std::vector<mu::Array> indices({rows.getVector(), cols.getVector(), layers.getVector()});
    return m_array.call("submat", mu::MultiArgFuncParams(&indices[0], 3));
}


/////////////////////////////////////////////////
/// \brief Calculate the sum of the referenced
/// data source.
///
/// \return mu::Value
///
/////////////////////////////////////////////////
mu::Value DataView::sum() const
{
    if (isTable())
        return m_table->sum(m_access.getIndices().row,
                            m_access.getIndices().col.subidx(m_axisCount),
                            m_access.getIndices().layer);

    return m_array.call("sum").front();
}


/////////////////////////////////////////////////
/// \brief Calculate the minimal value of the
/// referenced data source.
///
/// \return mu::Value
///
/////////////////////////////////////////////////
mu::Value DataView::min() const
{
    if (isTable())
        return m_table->min(m_access.getIndices().row,
                            m_access.getIndices().col.subidx(m_axisCount),
                            m_access.getIndices().layer);

    return m_array.call("min").front();
}


/////////////////////////////////////////////////
/// \brief Calculate the maximal value of the
/// referenced data source.
///
/// \return mu::Value
///
/////////////////////////////////////////////////
mu::Value DataView::max() const
{
    if (isTable())
        return m_table->max(m_access.getIndices().row,
                            m_access.getIndices().col.subidx(m_axisCount),
                            m_access.getIndices().layer);

    return m_array.call("max").front();
}


/////////////////////////////////////////////////
/// \brief Calculate the median value of the
/// referenced data source.
///
/// \return mu::Value
///
/////////////////////////////////////////////////
mu::Value DataView::med() const
{
    if (isTable())
        return m_table->med(m_access.getIndices().row,
                            m_access.getIndices().col.subidx(m_axisCount),
                            m_access.getIndices().layer);

    return m_array.call("med").front();
}







static void resolveTables(std::string& sLine, mu::Parser& _parser, MemoryManager& _data, int options);
static std::string handleCachedDataAccess(std::string& sLine, mu::Parser& _parser, MemoryManager& _data);
static void replaceSingleAccess(std::string& sLine, const std::string& sEntityOccurence, DataAccessParser&& _access, MemoryManager& _data, mu::Parser& _parser, int options);
static void replaceEntityOccurence(std::string& sLine, const std::string& sEntityOccurence, const std::string& sEntityName, const std::string& sEntityReplacement, const Indices& _idx, MemoryManager& _data, mu::Parser& _parser);
static std::string createMafDataAccessString(const std::string& sAccessString, mu::Parser& _parser);
static std::string createMafSelectorsDefinition(const std::string& sLine, const std::string& sType, mu::Parser& _parser);
static std::pair<std::string, bool> createMafVectorName(std::string sAccessString);
static std::vector<std::complex<double>> MafDataAccess(MemoryManager& _data, const std::string& sMafname, const std::string& sCache, std::string sMafAccess);
static std::string getMafFromAccessString(const std::string& sAccessString);
static std::string getMafAccessString(const std::string& sLine, const std::string& sEntity);
static void handleMafDataAccess(std::string& sLine, const std::string& sMafAccess, mu::Parser& _parser, MemoryManager& _data);
static StringView getLastToken(StringView sLine);

static const int sMafListLength = 21;
static std::string sMafList[sMafListLength] = {"std", "avg", "prd", "sum", "min", "max", "norm", "num", "cnt", "med", "and", "or", "xor", "size", "maxpos", "minpos", "exc", "skw", "rms", "stderr", "sheets"};


/////////////////////////////////////////////////
/// \brief Static helper function to detect a
/// possible assignment operator.
///
/// \param sCmd StringView
/// \return size_t
///
/////////////////////////////////////////////////
size_t findAssignmentOperator(StringView sCmd)
{
    size_t nQuotes = 0;

    for (size_t i = 0; i < sCmd.length(); i++)
    {
        if (isQuotationMark(sCmd, i))
            nQuotes++;

        if (!nQuotes)
        {
            if (sCmd[i] == '(' || sCmd[i] == '{')
            {
                size_t match = getMatchingParenthesis(sCmd.subview(i));

                if (match != std::string::npos)
                    i += match;
            }

            if (sCmd[i] == '='
                    && i > 0
                    && sCmd[i - 1] != '!'
                    && sCmd[i - 1] != '<'
                    && sCmd[i - 1] != '>'
                    && sCmd[i + 1] != '='
                    && sCmd[i - 1] != '=')
                return i;
        }
    }

    return std::string::npos;
}


/////////////////////////////////////////////////
/// \brief Searches the passed string for calls
/// to any table or cluster and replaces them with
/// internal vectors or their respective values.
///
/// \param sLine std::string&
/// \param _parser mu::Parser&
/// \param _data Datafile&
/// \param options int
/// \return std::string
///
/// This function actually delegates the hard work
/// to replaceDataEntities(), which is itself
/// public and replaces all calls to a single
/// data entity.
/////////////////////////////////////////////////
std::string getDataElements(std::string& sLine, mu::Parser& _parser, MemoryManager& _data, int options)
{
    // Evaluate possible cached equations
    if ((_parser.HasCachedAccess() || _parser.GetCachedEquation().length()) && !_parser.IsCompiling())
        return handleCachedDataAccess(sLine, _parser, _data);

    // Validate the number of parentheses
    if (!validateParenthesisNumber(sLine))
        throw SyntaxError(SyntaxError::UNMATCHED_PARENTHESIS, sLine, sLine.find_first_of("({[]})"));

    std::string sCache;             // Rueckgabe-string: Ggf. der linke Teil der Gleichung, falls es sich um eine Zuweisung handelt
    size_t eq_pos = std::string::npos;                // int zum Zwischenspeichern der Position des "="


    /* --> Jetzt folgt der ganze Spass fuer "cache(". Hier ist relativ viel aehnlich, allerdings gibt es
     *     noch den Fall, dass "cache(" links des "=" auftauchen darf, da es sich dabei um eine Zuweisung
     *     eines (oder mehrerer) Wert(e) an den Cache handelt. <--
     */
    if (_data.containsTables(sLine))
    {
        // Only try to find the position of the equality
        // sign, if the line does not start with a minus. In
        // these cases, it is most assured a parameter string
        // full of equality signs.
        if (sLine[sLine.find_first_not_of(' ')] != '-')
            eq_pos = findAssignmentOperator(sLine);

        // Try to handle the assignment operator shortcut
        if (eq_pos != std::string::npos)
        {
            StringView target(sLine, 0, eq_pos);
            target.strip();

            // Direct assignment shortcut
            if (target.find('(') != std::string::npos
                && target.subview(0, target.find('(')).find_first_of("+-*/^#.:?&%|<>{}[]=!\",") == std::string::npos
                && getMatchingParenthesis(target) == target.length() - 1)
            {
                sCache = target.to_string();

                StringView source(sLine, eq_pos + 1);
                source.strip();

                // Is the source also a complete table
                if (_data.isTable(source, true))
                {
                    // We need to parse the source first, because it might be a
                    // standard vector access, which does not work with this copy
                    // logic
                    DataAccessParser src(source, false);

                    // If it is not a matrix or the target is an existing var, fall back to standard parsing
                    if (!src.isMatrix() || _parser.ReadVar(sCache.substr(sCache.find('('))))
                    {
                        // Convert the StringView first, because its internal data
                        // will be mutated in the next step
                        std::string s = source.to_string();
                        sLine.erase(0, eq_pos + 1);
                        replaceSingleAccess(sLine, s, std::move(src), _data, _parser, options);
                        return sCache;
                    }

                    if (!_data.isTable(sCache))
                        _data.addTable(sCache, NumeReKernel::getInstance()->getSettings());

                    DataAccessParser tgt(sCache, true);

                    src.evalIndices();

                    _parser.DisableAccessCaching();
                    _data.copyTable(src.getDataObject(), src.getIndices(), tgt.getDataObject(), tgt.getIndices());
                    sLine = _parser.CreateTempVar(mu::Array(std::vector<std::complex<double>>({src.getIndices().row.size(),
                                                                                               src.getIndices().col.size(),
                                                                                               src.getIndices().layer.size()})));
                    return "";
                }
            }
        }

        if (eq_pos == std::string::npos              // gar kein "="?
            || !_data.isTable(StringView(sLine, 0, eq_pos)))   // nur links von "cache("?
        {
            resolveTables(sLine, _parser, _data, options);
            sCache.clear();
        }
        else
        {
            /* --> Nein? Dann ist das eine Zuweisung. Wird komplizierter zu loesen. Außerdem kann dann rechts von
             *     "=" immer noch "cache(" auftreten. <--
             * --> Suchen wir zuerst mal nach der Position des "=" und speichern diese in eq_pos <--
             */
            // --> Teilen wir nun sLine an "=": Der Teillinks in sCache, der Teil rechts in sLine_Temp <--

            sCache = sLine.substr(0, eq_pos);
            StripSpaces(sCache);

            while (sCache[0] == '(')
                sCache.erase(0, 1);

            // --> Gibt's innerhalb von "cache()" nochmal einen Ausdruck "cache("? <--
            if (_data.containsTables(sCache.substr(sCache.find('(') + 1)))
            {
                std::string sLine_Temp = sCache.substr(sCache.find('(') + 1);
                resolveTables(sLine_Temp, _parser, _data, options);
                sCache = sCache.substr(0, sCache.find('(') + 1) + sLine_Temp;
            }

            sLine.erase(0, eq_pos + 1);

            // --> Gibt es rechts von "=" nochmals "cache("? <--
            if (_data.containsTables(sLine))
                resolveTables(sLine, _parser, _data, options);
        }
    }

    return sCache;
}


/////////////////////////////////////////////////
/// \brief Resolves every call to a table.
///
/// \param sLine std::string&
/// \param _parser mu::Parser&
/// \param _data Datafile&
/// \param options int
/// \return void
///
/////////////////////////////////////////////////
static void resolveTables(std::string& sLine, mu::Parser& _parser, MemoryManager& _data, int options)
{
    // Try to find every cache and handle its contents
    if (_data.containsTables(sLine))
    {
        // Resolve table methods before the complete resolution
        // (some methods need to have the complete tables at hand)
        for (auto iter = _data.getTableMap().begin(); iter != _data.getTableMap().end(); iter++)
        {
            size_t nPos = 0;

            // handle MAF methods. sEntity already has "(" at its back
            while ((nPos = sLine.find(iter->first + "().", nPos)) != std::string::npos)
            {
                if (isInQuotes(sLine, nPos, true)
                    || (nPos && (!isDelimiter(sLine[nPos - 1]) || sLine[nPos - 1] == '~')))
                {
                    nPos++;
                    continue;
                }

                handleMafDataAccess(sLine,
                                    getMafAccessString(sLine, iter->first+"("),
                                    _parser,
                                    _data);
            }
        }

        for (auto iter = _data.getTableMap().begin(); iter != _data.getTableMap().end(); iter++)
        {
            if (sLine.find((iter->first) + "(") != std::string::npos)
                replaceDataEntities(sLine, iter->first + "(", _data, _parser, options);
        }
    }
}


/////////////////////////////////////////////////
/// \brief This function replaces all calls to a
/// single data entity with an internal vector or
/// its value, respectively.
///
/// \param sLine std::string&
/// \param sEntity const std::string&
/// \param _data Datafile&
/// \param _parser mu::Parser&
/// \param options int
/// \return void
///
/// Because this function calls the index parser,
/// it will automatically resolve all nested calls
/// to any data entity included in the current call
/// to the specified data entity.
/////////////////////////////////////////////////
void replaceDataEntities(std::string& sLine, const std::string& sEntity, MemoryManager& _data, mu::Parser& _parser, int options)
{
    size_t nPos = 0;

    // Replace all remaining occurences with actual vectors
    while ((nPos = sLine.find(sEntity, nPos)) != std::string::npos)
    {
        // Ensure that this is delimited occurence
        if (nPos && ((!isDelimiter(sLine[nPos - 1]) || sLine[nPos - 1] == '~')
                     || isInQuotes(sLine, nPos, true)))
        {
            nPos++;
            continue;
        }

        // Get the current entity
        StringView sEntityOccurence(sLine, nPos);
        sEntityOccurence = sEntityOccurence.subview(0, getMatchingParenthesis(sEntityOccurence) + 1);

        // Decode and replace the current detected data entity access
        replaceSingleAccess(sLine,
                            sEntityOccurence.to_string(),
                            DataAccessParser(sEntityOccurence, false),
                            _data,
                            _parser,
                            options);
    }
}


/////////////////////////////////////////////////
/// \brief Decode and replace a single detected
/// data entity access.
///
/// \param sLine std::string&
/// \param sEntityOccurence const std::string&
/// \param _access DataAccessParser&&
/// \param _data MemoryManager&
/// \param _parser mu::Parser&
/// \param options int
/// \return void
///
/////////////////////////////////////////////////
static void replaceSingleAccess(std::string& sLine, const std::string& sEntityOccurence, DataAccessParser&& _access, MemoryManager& _data, mu::Parser& _parser, int options)
{
    mu::Array vEntityContents;
    const std::string& sEntityName = _access.getDataObject();
    bool bWriteFileName = false;
    Indices& _idx = _access.getIndices();

    // check the indices, whether they are possible in the current context
    if (!isValidIndexSet(_idx))
        throw SyntaxError(SyntaxError::INVALID_INDEX, sLine, SyntaxError::invalid_position, _access.getIndexString());

    // evaluate the indices
    _access.evalIndices(_idx.col.size() > 1 && _idx.col.size() > 1);

    if (_idx.layer.isString()
        && _idx.col.isString()
        && _idx.row.isString())
        bWriteFileName = true;

    // Handle the filename and headline access different from the usual data access
    if (bWriteFileName)
    {
        // Get the file name (or the cache table name)
        vEntityContents.push_back(_data.getDataFileName(sEntityName));
    }
    else
    {
        // This is a usual data access
        // create a vector containing the data
        vEntityContents = _data.getTable(sEntityName).read(_idx.row, _idx.col, _idx.layer);
    }

    // replace the occurences
    // Define the vector name
    std::string sEntityReplacement = replaceToVectorname(sEntityOccurence);

    // Set the vector variable and its value for the parser
    _parser.SetInternalVar(sEntityReplacement, vEntityContents);

    // Cache the current access if needed
    if (_parser.IsCompiling() && _parser.CanCacheAccess())
    {
        mu::CachedDataAccess _access = {sEntityName + "(" + _idx.sCompiledAccessEquation + ")",
                                        sEntityReplacement, sEntityName,
                                        mu::CachedDataAccess::NO_FLAG
                                       };
        _parser.CacheCurrentAccess(_access);
    }

    // Replace the occurences
    replaceEntityOccurence(sLine, sEntityOccurence, sEntityName, sEntityReplacement, _idx, _data, _parser);
}


/////////////////////////////////////////////////
/// \brief This function handles cached data
/// access strings, which may be available in the
/// parser.
///
/// \param sLine std::string&
/// \param _parser mu::Parser&
/// \param _data Datafile&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string handleCachedDataAccess(std::string& sLine, mu::Parser& _parser, MemoryManager& _data)
{
    for (size_t i = 0; i < _parser.HasCachedAccess(); i++)
    {
        // Get the current cached data access
        const mu::CachedDataAccess& _access = _parser.GetCachedAccess(i);

        if (_access.flags & mu::CachedDataAccess::IS_TABLE_METHOD)
        {
            // handle cached MAF methods
            _parser.SetInternalVar(_access.sVectorName, MafDataAccess(_data,
                                   getMafFromAccessString(_access.sAccessEquation),
                                   _access.sCacheName,
                                   createMafDataAccessString(_access.sAccessEquation, _parser)));
            continue;
        }

        // Create an index
        Indices _idx;

        // Read the indices
        getIndices(_access.sAccessEquation, _idx, _parser, _data, false);

        // check the indices
        if (!isValidIndexSet(_idx))
            throw SyntaxError(SyntaxError::INVALID_INDEX, sLine, SyntaxError::invalid_position,
                              _idx.row.to_string() + ", " + _idx.col.to_string());

        const Table& table = _data.getTable(_access.sCacheName);

        // Evaluate the indices
        if (_idx.row.isOpenEnd())
            _idx.row.setRange(0, table.getRows() - 1);

        if (_idx.col.isOpenEnd())
            _idx.col.setRange(0, table.getCols() - 1);

        if (_idx.layer.isOpenEnd())
            _idx.layer.setRange(0, table.getSheets() - 1);

        // Handle the filename and headline access different from the usual data access
        if (_idx.layer.isString() && _idx.col.isString() && _idx.row.isString())
        {
            // Get the file name (or the cache table name)
            mu::Variable* var = _parser.GetInternalVar(_access.sVectorName);
            var->std::vector<mu::Value>::assign(1ull, _data.getDataFileName(_access.sCacheName));
        }
        else
        {
            // Get new data and update the stored elements in the internal representation
            _data.getTable(_access.sCacheName).copyElementsInto(_parser.GetInternalVar(_access.sVectorName),
                                                                _idx.row,
                                                                _idx.col,
                                                                _idx.layer);
        }
    }

    // Update the equation (probably there are cached elements, which could not be cached)
    sLine = _parser.GetCachedEquation();
    return _parser.GetCachedTarget();
}


/////////////////////////////////////////////////
/// \brief This function replaces every occurence
/// of the entity with either the vector name for
/// the parser or with its statistics value.
///
/// \param sLine std::string&
/// \param sEntityOccurence const std::string&
/// \param sEntityName const std::string&
/// \param sEntityReplacement const std::string&
/// \param _idx const Indices&
/// \param _data Datafile&
/// \param _parser mu::Parser&
/// \return void
///
/////////////////////////////////////////////////
static void replaceEntityOccurence(std::string& sLine, const std::string& sEntityOccurence, const std::string& sEntityName, const std::string& sEntityReplacement, const Indices& _idx, MemoryManager& _data, mu::Parser& _parser)
{
    sLine = " " + sLine + " ";

    size_t nPos = 0;

    // As long as the entity occurs
    while ((nPos = sLine.find(sEntityOccurence, nPos)) != std::string::npos)
    {
        // if the last character before the current occurence is
        // alphanumeric, then ignore this occurence
        if (nPos && (isalnum(sLine[nPos - 1]) || sLine[nPos - 1] == '_'))
        {
            nPos++;
            continue;
        }

        // Simply replace it with the vector name
        sLine.replace(nPos, sEntityOccurence.length(), sEntityReplacement);
    }
}


/////////////////////////////////////////////////
/// \brief This function handles the MAF data
/// access using methods.
///
/// \param sLine std::string&
/// \param sMafAccess const std::string&
/// \param _parser mu::Parser&
/// \param _data Datafile&
/// \return void
///
/////////////////////////////////////////////////
static void handleMafDataAccess(std::string& sLine, const std::string& sMafAccess, mu::Parser& _parser, MemoryManager& _data)
{
    size_t nPos = 0;

    // Replace the access string with its corresponding vector name
    std::pair<std::string, bool> sVectorResult = createMafVectorName(sMafAccess);

    // If the return value is not already a numerical vector
    if (!sVectorResult.second)
    {
        // Set the vector variable with its value for the parser
        _parser.SetInternalVar(sVectorResult.first,
                               MafDataAccess(_data,
                                             getMafFromAccessString(sMafAccess),
                                             sMafAccess.substr(0, sMafAccess.find('(')),
                                             createMafDataAccessString(sMafAccess, _parser)));

        // Create a cached access and store it
        mu::CachedDataAccess _access = {sMafAccess,
                                        sVectorResult.first,
                                        sMafAccess.substr(0, sMafAccess.find('(')),
                                        mu::CachedDataAccess::IS_TABLE_METHOD
                                       };
        _parser.CacheCurrentAccess(_access);
    }
    else
        _parser.DisableAccessCaching();

    // Replace every occurence
    while ((nPos = sLine.find(sMafAccess, nPos)) != std::string::npos)
    {
        if (isInQuotes(sLine, nPos, true))
        {
            nPos++;
            continue;
        }

        sLine.replace(nPos, sMafAccess.length(), sVectorResult.first);
    }
}


/////////////////////////////////////////////////
/// \brief This function returns the modifier
/// list obtained from the method string.
///
/// \param sAccessString const std::string&
/// \param _parser mu::Parser&
/// \return std::string
///
/// Pass 'DATA().FNC().cols().rows().grid().every(a,b)'
/////////////////////////////////////////////////
static std::string createMafDataAccessString(const std::string& sAccessString, mu::Parser& _parser)
{
    std::string sDataMaf;

    if (sAccessString.find(".scwin(") != std::string::npos)
    {
        StringView argList(sAccessString, sAccessString.find(".scwin(")+6);
        argList.remove_from(getMatchingParenthesis(argList));
        EndlessVector<StringView> args = getAllArguments(argList.subview(1));
        sDataMaf += "cols window=({" + args[1].to_string() + ",0},{" + (args[2].length() ? args[2].to_string() : std::string("1")) + ",1}) "
            + createMafSelectorsDefinition(".every({" + args[0].to_string() + "})", "every", _parser);
    }

    if (sAccessString.find(".srwin(") != std::string::npos)
    {
        StringView argList(sAccessString, sAccessString.find(".srwin(")+6);
        argList.remove_from(getMatchingParenthesis(argList));
        EndlessVector<StringView> args = getAllArguments(argList.subview(1));
        sDataMaf += "lines window=({0," + args[1].to_string() + "},{1," + (args[2].length() ? args[2].to_string() : std::string("1")) + "}) "
            + createMafSelectorsDefinition(".every({" + args[0].to_string() + "})", "every", _parser);
    }

    if (sAccessString.find(".grid") != std::string::npos)
        sDataMaf += "grid";

    if (sAccessString.find(".cols") != std::string::npos)
        sDataMaf += "cols";

    if (sAccessString.find(".lines") != std::string::npos)
        sDataMaf += "lines";

    if (sAccessString.find(".rows") != std::string::npos)
        sDataMaf += "lines";

    if (sAccessString.find(".every(") != std::string::npos)
        sDataMaf += createMafSelectorsDefinition(sAccessString, "every", _parser);

    if (sAccessString.find(".cells(") != std::string::npos)
        sDataMaf += createMafSelectorsDefinition(sAccessString, "cells", _parser);

    if (sAccessString.find(".slices(") != std::string::npos)
        sDataMaf += createMafSelectorsDefinition(sAccessString, "slices", _parser);

    return sDataMaf;
}


/////////////////////////////////////////////////
/// \brief This function returns the name of the
/// MAF.
///
/// \param sAccessString const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string getMafFromAccessString(const std::string& sAccessString)
{
    size_t pos = 0;

    for (int i = 0; i < sMafListLength; i++)
    {
        pos = sAccessString.find("." + sMafList[i]);

        if (pos != std::string::npos
                && (pos + sMafList[i].length() + 1 >= sAccessString.length() || sAccessString[pos + sMafList[i].length() + 1] == '.' || isDelimiter(sAccessString[pos + sMafList[i].length() + 1])))
            return sMafList[i];
    }

    // Special case: we only have TAB().rows or TAB().cols
    if ((pos = sAccessString.find(".rows")) != std::string::npos)
    {
        if (pos + 4 + 1 >= sAccessString.length()
                || sAccessString[pos + 4 + 1] == '.'
                || isDelimiter(sAccessString[pos + 4 + 1]))
            return "rows";

    }
    else if ((pos = sAccessString.find(".cols")) != std::string::npos)
    {
        if (pos + 4 + 1 >= sAccessString.length()
                || sAccessString[pos + 4 + 1] == '.'
                || isDelimiter(sAccessString[pos + 4 + 1]))
            return "cols";

    }

    return "";
}


/////////////////////////////////////////////////
/// \brief This function simply performs the MAF
/// access and returns the vector of the results.
///
/// \param _data Datafile&
/// \param sMafname const std::string&
/// \param sCache const std::string&
/// \param sMafAccess std::string
/// \return std::vector<std::complex<double>>
///
/////////////////////////////////////////////////
static std::vector<std::complex<double>> MafDataAccess(MemoryManager& _data, const std::string& sMafname, const std::string& sCache, std::string sMafAccess)
{
    if (sMafname == "std")
        return _data.std(sCache, sMafAccess);

    if (sMafname == "avg")
        return _data.avg(sCache, sMafAccess);

    if (sMafname == "prd")
        return _data.prd(sCache, sMafAccess);

    if (sMafname == "sum")
        return _data.sum(sCache, sMafAccess);

    if (sMafname == "min")
        return _data.min(sCache, sMafAccess);

    if (sMafname == "max")
        return _data.max(sCache, sMafAccess);

    if (sMafname == "norm")
        return _data.norm(sCache, sMafAccess);

    if (sMafname == "num")
        return _data.num(sCache, sMafAccess);

    if (sMafname == "cnt")
        return _data.cnt(sCache, sMafAccess);

    if (sMafname == "med")
        return _data.med(sCache, sMafAccess);

    if (sMafname == "and")
        return _data.and_func(sCache, sMafAccess);

    if (sMafname == "or")
        return _data.or_func(sCache, sMafAccess);

    if (sMafname == "xor")
        return _data.xor_func(sCache, sMafAccess);

    if (sMafname == "exc")
        return _data.exc(sCache, sMafAccess);

    if (sMafname == "skw")
        return _data.skew(sCache, sMafAccess);

    if (sMafname == "rms")
        return _data.rms(sCache, sMafAccess);

    if (sMafname == "stderr")
        return _data.stderr_func(sCache, sMafAccess);

    if (sMafname == "size")
        return _data.size(sCache, sMafAccess);

    if (sMafname == "rows")
    {
        if (sMafAccess.find("lines") != std::string::npos)
            sMafAccess.erase(sMafAccess.find("lines"), 5);

        return std::vector<std::complex<double>>(1, _data.size(sCache, sMafAccess)[0]);
    }

    if (sMafname == "cols")
    {
        if (sMafAccess.find("cols") != std::string::npos)
            sMafAccess.erase(sMafAccess.find("cols"), 4);

        return std::vector<std::complex<double>>(1, _data.size(sCache, sMafAccess)[1]);
    }

    if (sMafname == "sheets")
        return std::vector<std::complex<double>>(1, _data.getTable(sCache).getSheets());

    if (sMafname == "maxpos")
        return _data.maxpos(sCache, sMafAccess);

    if (sMafname == "minpos")
        return _data.minpos(sCache, sMafAccess);

    // return a vector with one NAN
    return std::vector<std::complex<double>>(1, NAN);
}


/////////////////////////////////////////////////
/// \brief This function creates an every
/// definition from the methods, which the
/// Datafile class is able to parse.
///
/// \param sLine const std::string&
/// \param sType const std::string&
/// \param _parser mu::Parser&
/// \return string
///
/////////////////////////////////////////////////
static std::string createMafSelectorsDefinition(const std::string& sLine, const std::string& sType, mu::Parser& _parser)
{
    std::string sExpr = sLine.substr(sLine.find("." + sType + "(") + 1 + sType.length());
    sExpr.erase(getMatchingParenthesis(sExpr) + 1);

    // Resolve possible remaining calls to data tables or clusters
    getDataElements(sExpr, _parser, NumeReKernel::getInstance()->getMemoryManager());
    StripSpaces(sExpr);

    return sType + "=" + sExpr + " ";
}


/////////////////////////////////////////////////
/// \brief Realizes the "aliasof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_aliasof(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    _kernel->getParser().SetExpr(sMethodArguments);
    mu::Array a = _kernel->getParser().Eval();

    _kernel->getMemoryManager().addReference(sTableName, a.front().getStr());
    _kernel->getParser().SetInternalVar(sResultVectorName, a);

    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "convert()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_convert(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);
    sMethodArguments = "auto";

    if (nResults > 1)
        sMethodArguments = v[1].get().front().getStr();

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());

    if (!_kernel->getMemoryManager().getTable(sTableName).convertColumns(cols, sheets, sMethodArguments))
        sMethodArguments.clear();

    _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(sMethodArguments));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "typeof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_typeof(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    VectorIndex sheets(0);

    if (nResults > 1)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[1].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());

    std::vector<std::string> vRet;

    for (size_t i = 0; i < cols.size(); i++)
    {
        TableColumn::ColumnType type = _kernel->getMemoryManager().getTable(sTableName).getType(cols.subidx(i, 1), sheets.front());
        vRet.push_back(TableColumn::typeToString(type));
    }

    if (vRet.size())
        _kernel->getParser().SetInternalVar(sResultVectorName, vRet);
    else
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(""));

    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "categoriesof()" table
/// method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_categories(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    VectorIndex sheets(0);

    if (nResults > 1)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[1].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    mu::Array vCategories = _kernel->getMemoryManager().getTable(sTableName).getCategoryList(cols, sheets);

    if (!vCategories.size())
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(""));
    else
        _kernel->getParser().SetInternalVar(sResultVectorName, vCategories);

    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "getunit()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_getunit(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    mu::Array vUnits;

    VectorIndex sheets(0);

    if (nResults > 1)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[1].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    Table& table = _kernel->getMemoryManager().getTable(sTableName);

    for (int i : cols)
    {
        vUnits.push_back(table.getUnit(i, sheets.front()));
    }

    _kernel->getParser().SetInternalVar(sResultVectorName, vUnits);
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "setunit()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_setunit(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    if (nResults < 2)
    {
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(""));
        return sResultVectorName;
    }

    VectorIndex sheets(0);

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    Table& table = _kernel->getMemoryManager().getTable(sTableName);

    for (size_t i = 0; i < std::max(cols.size(), v[1].get().size()); i++)
    {
        table.setUnit(cols[i], sheets.front(), v[1].get().get(i).getStr());
    }

    _kernel->getParser().SetInternalVar(sResultVectorName, v[1].get());
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "toSIunits()" table
/// method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_toSiUnits(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    UnitConversionMode mode = MODE_DIRECT;

    int nResults = 0;
    const mu::StackItem* v = nullptr;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    v = _kernel->getParser().Eval(nResults);

    VectorIndex sheets(0);

    if (nResults > 3)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[3].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());

    if (nResults > 1)
    {
        if (v[1].get().front() == mu::Value("base"))
            mode = MODE_BASESI;
        else if (v[1].get().front() == mu::Value("simplify"))
            mode = MODE_SIMPLIFY;

        if (nResults > 2)
        {
            if (mu::all(v[2].get()))
            {
                mu::Array vUnits;

                for (int i : cols)
                {
                    vUnits.push_back(_kernel->getMemoryManager().getTable(sTableName).showUnitConversion(i, sheets.front(), mode));
                }

                _kernel->getParser().SetInternalVar(sResultVectorName, vUnits);
                return sResultVectorName;
            }
        }
    }

    _kernel->getParser().SetInternalVar(sResultVectorName, _kernel->getMemoryManager().getTable(sTableName).toSiUnits(cols, sheets, mode));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "inSIunits()" table
/// method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_asSiUnits(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    UnitConversionMode mode = MODE_DIRECT;

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());

    if (nResults > 1)
    {
        if (v[1].get().front() == mu::Value("base"))
            mode = MODE_BASESI;
        else if (v[1].get().front() == mu::Value("simplify"))
            mode = MODE_SIMPLIFY;
    }

    _kernel->getParser().SetInternalVar(sResultVectorName, _kernel->getMemoryManager().getTable(sTableName).asSiUnits(cols.front(), sheets.front(), mode));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "categorize()" table
/// method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_categorize(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    std::vector<std::string> vCategories;
    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    Table& table = _kernel->getMemoryManager().getTable(sTableName);

    if (nResults < 2 || v[1].get().isVoid())
    {
        // Only convert to categories here
        if (!table.convertColumns(cols, sheets, "category"))
            _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(""));
        else
        {
            mu::Array cats = table.getCategoryList(cols, sheets);

            if (!cats.size())
                _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(""));
            else
                _kernel->getParser().SetInternalVar(sResultVectorName, cats);
        }

        return sResultVectorName;
    }

    vCategories = v[1].get().as_str_vector();

    if (table.setCategories(cols, sheets, vCategories))
    {
        mu::Array cats = table.getCategoryList(cols, sheets);

        if (!cats.size())
            _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(""));
        else
            _kernel->getParser().SetInternalVar(sResultVectorName, cats);

        return sResultVectorName;
    }

    _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(""));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "replacevals()" table
/// method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_replacevals(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    bool enableRegEx = false;

    if (nResults < 3)
        throw SyntaxError(SyntaxError::TOO_FEW_ARGS, sTableName + "().replacevals()", ".replacevals(", ".replacevals(");

    if (nResults > 3)
        enableRegEx = mu::all(v[3].get());

    VectorIndex sheets(0);

    if (nResults > 4)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[4].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).replaceVals(cols,
                                                                                                               sheets.front(),
                                                                                                               v[1].get(),
                                                                                                               v[2].get(),
                                                                                                               enableRegEx)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "fndcols()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_findCols(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    bool enableRegEx = false;

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    if (nResults > 1)
        enableRegEx = mu::all(v[1].get());

    VectorIndex sheets(0);

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    std::vector<size_t> cols = _kernel->getMemoryManager().getTable(sTableName).findCols(v[0].get().as_str_vector(),
                                                                                         sheets.front(),
                                                                                         enableRegEx,
                                                                                         false);

    if (cols.size())
        _kernel->getParser().SetInternalVar(sResultVectorName, cols);
    else
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(NAN));

    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "fndsheets()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_findSheets(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    bool enableRegEx = false;

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    if (nResults > 1)
        enableRegEx = mu::all(v[1].get());

    std::vector<size_t> cols = _kernel->getMemoryManager().getTable(sTableName).findSheets(v[0].get().as_str_vector(),
                                                                                           enableRegEx,
                                                                                           false);

    if (cols.size())
        _kernel->getParser().SetInternalVar(sResultVectorName, cols);
    else
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(NAN));

    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "countif()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_counteq(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 3)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[3].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    bool enableRegEx = false;

    if (nResults < 2)
    {
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(NAN));
        return sResultVectorName;
    }

    if (nResults > 2)
        enableRegEx = mu::all(v[2].get());

    std::vector<size_t> count = _kernel->getMemoryManager().getTable(sTableName).countIfEqual(cols, sheets.front(), v[1].get(), enableRegEx);

    if (count.size())
        _kernel->getParser().SetInternalVar(sResultVectorName, count);
    else
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(NAN));

    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "indexof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_index(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 3)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[3].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    bool enableRegEx = false;

    if (nResults < 2)
    {
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(NAN));
        return sResultVectorName;
    }

    if (nResults > 2)
        enableRegEx = mu::all(v[2].get());

    _kernel->getParser().SetInternalVar(sResultVectorName, _kernel->getMemoryManager().getTable(sTableName).getIndex(cols.front(),
                                                                                                                     sheets.front(),
                                                                                                                     v[1].get(),
                                                                                                                     enableRegEx));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "covarof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_cov(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    if (nResults < 2)
        throw SyntaxError(SyntaxError::TOO_FEW_COLS, sTableName + "().covarof()", ".covarof(", ".covarof(");

    VectorIndex sheets(0);

    if (nResults > 4)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[4].get(), sTableName);

    VectorIndex cols1 = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    VectorIndex cols2 = _kernel->getMemoryManager().arrayToIndex(v[1].get(), sTableName, sheets.front());

    VectorIndex vIndex1(0, VectorIndex::OPEN_END);
    VectorIndex vIndex2(0, VectorIndex::OPEN_END);

    if (nResults > 2)
    {
        vIndex1 = VectorIndex(v[2].get());

        if (nResults > 3)
            vIndex2 = VectorIndex(v[3].get());
    }

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).getCovariance(cols1.front(),
                                                                                                                 vIndex1,
                                                                                                                 cols2.front(),
                                                                                                                 vIndex2,
                                                                                                                 sheets.front())));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "pcorrof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_pcorr(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    if (nResults < 2)
        throw SyntaxError(SyntaxError::TOO_FEW_COLS, sTableName + "().pcorrof()", ".pcorrof(", ".pcorrof(");

    VectorIndex sheets(0);

    if (nResults > 4)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[4].get(), sTableName);

    VectorIndex cols1 = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    VectorIndex cols2 = _kernel->getMemoryManager().arrayToIndex(v[1].get(), sTableName, sheets.front());

    VectorIndex vIndex1(0, VectorIndex::OPEN_END);
    VectorIndex vIndex2(0, VectorIndex::OPEN_END);

    if (nResults > 2)
    {
        vIndex1 = VectorIndex(v[2].get());

        if (nResults > 3)
            vIndex2 = VectorIndex(v[3].get());
    }

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).getPearsonCorr(cols1.front(),
                                                                                                                  vIndex1,
                                                                                                                  cols2.front(),
                                                                                                                  vIndex2,
                                                                                                                  sheets.front())));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "scorrof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_scorr(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    if (nResults < 2)
        throw SyntaxError(SyntaxError::TOO_FEW_COLS, sTableName + "().scorrof()", ".scorrof(", ".scorrof(");

    VectorIndex sheets(0);

    if (nResults > 4)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[4].get(), sTableName);

    VectorIndex cols1 = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    VectorIndex cols2 = _kernel->getMemoryManager().arrayToIndex(v[1].get(), sTableName, sheets.front());

    VectorIndex vIndex1(0, VectorIndex::OPEN_END);
    VectorIndex vIndex2(0, VectorIndex::OPEN_END);

    if (nResults > 2)
    {
        vIndex1 = VectorIndex(v[2].get());

        if (nResults > 3)
            vIndex2 = VectorIndex(v[3].get());
    }

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).getSpearmanCorr(cols1.front(),
                                                                                                                   vIndex1,
                                                                                                                   cols2.front(),
                                                                                                                   vIndex2,
                                                                                                                   sheets.front())));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "zscoreof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_zscore(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    VectorIndex vIndex(0, VectorIndex::OPEN_END);

    if (nResults > 1)
        vIndex = VectorIndex(v[1].get());

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        _kernel->getMemoryManager().getTable(sTableName).getZScore(cols.front(),
                                                                                                   vIndex,
                                                                                                   sheets.front()));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "anovaof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_anova(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    if (nResults < 2)
        throw SyntaxError(SyntaxError::TOO_FEW_COLS, sTableName + "().anovaof()", ".anovaof(", ".anovaof(");

    VectorIndex sheets(0);

    if (nResults > 4)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[4].get(), sTableName);

    VectorIndex cols1 = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    VectorIndex cols2 = _kernel->getMemoryManager().arrayToIndex(v[1].get(), sTableName, sheets.front());

    VectorIndex vIndex(0, VectorIndex::OPEN_END);
    double significance = 0.05;

    if (nResults > 2)
    {
        significance = v[2].get().front().getNum().asF64();

        if (nResults > 3)
            vIndex = VectorIndex(v[3].get());
    }

    std::vector<AnovaResult> res = _kernel->getMemoryManager().getTable(sTableName).getAnova(cols1,
                                                                                             cols2.front(),
                                                                                             vIndex,
                                                                                             sheets.front(),
                                                                                             significance);

    mu::Array results;

    for (size_t i = 0; i < res.size(); i++)
    {
        mu::Array anovaSet;
        std::string sAnovaSetName = res.size() > 1 ? ("[" + res[i].name + "]") : "";

        anovaSet.push_back("FisherRatio");
        anovaSet.push_back(res[i].m_FRatio);
        anovaSet.push_back("FisherSignificanceVal");
        anovaSet.push_back(res[i].m_significanceVal);
        anovaSet.push_back("SignificanceLevel");
        anovaSet.push_back(res[i].m_significance);
        anovaSet.push_back("SignificantVariation");
        anovaSet.push_back(res[i].m_isSignificant);
        anovaSet.push_back("Categories");
        anovaSet.push_back(res[i].m_numCategories);

        if (res.size() > 1)
        {
            results.push_back(sAnovaSetName);
            results.push_back(anovaSet);
        }
        else
            results = anovaSet;
    }

    _kernel->getParser().SetInternalVar(sResultVectorName, results);
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "kmeansof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_kmeans(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    if (nResults < 2)
        throw SyntaxError(SyntaxError::TOO_FEW_COLS, sTableName + "().kmeansof()", ".kmeansof(", ".kmeansof(");

    VectorIndex sheets(0);

    if (nResults > 5)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[5].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    size_t nClusters = v[1].get().getAsScalarInt();

    size_t maxIterations = 100;
    Table::KmeansInit init_method = Table::KmeansInit::INIT_RANDOM;
    size_t n_init = 10;

    if (nResults > 2)
    {
        maxIterations = v[2].get().getAsScalarInt();

        if (nResults > 3)
        {
            init_method = Table::stringToKmeansInit(v[3].get().front().getStr());

            if (nResults > 4)
                n_init = v[4].get().getAsScalarInt();
            else
            {
                // scikit: When n_init='auto', the number of runs depends on the value
                // of init: 10 if using init='random' or init is a callable; 1 if using init='k-means++'
                if (init_method != Table::KmeansInit::INIT_RANDOM)
                    n_init = 1;
            }
        }
    }

    Table& table = _kernel->getMemoryManager().getTable(sTableName);
    KMeansResult bestRes = table.getKMeans(cols, sheets.front(), nClusters, maxIterations, init_method);

    for (size_t re_inits = 1; re_inits < n_init; re_inits++)
    {
        KMeansResult res = table.getKMeans(cols, sheets.front(), nClusters, maxIterations, init_method);

        if (res.inertia < bestRes.inertia)
            bestRes = res;
    }

    _kernel->getParser().SetInternalVar(sResultVectorName, bestRes.cluster_labels);
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "binsof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_binsof(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());

    size_t nBins = 0;

    if (nResults > 1)
        nBins = v[1].get().getAsScalarInt();

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        _kernel->getMemoryManager().getTable(sTableName).getBins(cols.front(),
                                                                                                 sheets.front(),
                                                                                                 nBins));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "rankof()" table method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_rank(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 3)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[3].get(), sTableName);

    VectorIndex vIndex(0, VectorIndex::OPEN_END);
    Table::RankingStrategy _strat = Table::RANK_COMPETETIVE;
    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());

    if (nResults > 1)
    {
        if (v[1].get().front() == mu::Value("f"))
            _strat = Table::RANK_FRACTIONAL;
        else if (v[1].get().front() == mu::Value("d"))
            _strat = Table::RANK_DENSE;

        if (nResults > 2)
            vIndex = VectorIndex(v[2].get());
    }

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        _kernel->getMemoryManager().getTable(sTableName).getRank(cols.front(),
                                                                                                 vIndex,
                                                                                                 sheets.front(),
                                                                                                 _strat));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "describe()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_annotate(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    _kernel->getMemoryManager().getTable(sTableName).writeComment(v[0].get().front().getStr());
    _kernel->getParser().SetInternalVar(sResultVectorName, v[0].get().front());
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "insertblock()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_insertBlock(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    size_t atRow = v[0].get().getAsScalarInt() - 1;

    if (nResults < 2)
    {
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(false));
        return sResultVectorName;
    }

    VectorIndex sheets(0);

    if (nResults > 4)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[4].get(), sTableName);

    VectorIndex atCols = _kernel->getMemoryManager().arrayToIndex(v[1].get(), sTableName, sheets.front());

    size_t rows = 1;
    size_t cols = 1;

    if (nResults > 2)
        rows = v[2].get().getAsScalarInt();

    if (nResults > 3)
        cols = v[3].get().getAsScalarInt();

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).insertBlock(atRow,
                                                                                                               atCols.front(),
                                                                                                               sheets.front(),
                                                                                                               rows,
                                                                                                               cols)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "insertcols()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_insertCols(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());
    size_t num = 1;

    if (nResults > 1)
        num = v[1].get().getAsScalarInt();

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).insertCols(cols.front(),
                                                                                                              sheets.front(),
                                                                                                              num)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "insertrows()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_insertRows(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    size_t row = v[0].get().getAsScalarInt() - 1;
    size_t num = 1;

    if (nResults > 1)
        num = v[1].get().getAsScalarInt();

    VectorIndex sheets(0);

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).insertRows(row, sheets.front(), num)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "insertsheets()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_insertSheets(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    VectorIndex sheet = _kernel->getMemoryManager().arrayToSheetIndex(v[0].get(), sTableName);
    size_t num = 1;

    if (nResults > 1)
        num = v[1].get().getAsScalarInt();

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).insertSheets(sheet.front(), num)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "removeblock()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_removeBlock(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    size_t atRow = v[0].get().getAsScalarInt() - 1;

    if (nResults < 2)
    {
        _kernel->getParser().SetInternalVar(sResultVectorName, mu::Value(false));
        return sResultVectorName;
    }

    VectorIndex sheets(0);

    if (nResults > 4)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[4].get(), sTableName);

    VectorIndex atCols = _kernel->getMemoryManager().arrayToIndex(v[1].get(), sTableName, sheets.front());

    size_t rows = 1;
    size_t cols = 1;

    if (nResults > 2)
        rows = v[2].get().getAsScalarInt();

    if (nResults > 3)
        cols = v[3].get().getAsScalarInt();

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).removeBlock(atRow,
                                                                                                               atCols.front(),
                                                                                                               sheets.front(),
                                                                                                               rows,
                                                                                                               cols)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "removecols()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_removeCols(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 1)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[1].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).removeCols(cols, sheets.front())));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "removerows()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_removeRows(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults > 1)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[1].get(), sTableName);

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).removeRows(VectorIndex(v[0].get()),
                                                                                                              sheets.front())));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "removesheets()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_removeSheets(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    int nResults = 0;
    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);

    VectorIndex sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[0].get(), sTableName);

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).removeSheets(sheets)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "reordercols()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_reorderCols(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    VectorIndex vNewOrder;
    int nResults = 0;

    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    VectorIndex sheets(0);

    if (nResults < 2)
        throw SyntaxError(SyntaxError::TOO_FEW_ARGS, sTableName + "().reordercols()", ".reordercols(", ".reordercols(");

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    VectorIndex cols = _kernel->getMemoryManager().arrayToIndex(v[0].get(), sTableName, sheets.front());

    vNewOrder = VectorIndex(v[1].get());

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).reorderCols(cols,
                                                                                                               sheets.front(),
                                                                                                               vNewOrder)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "reorderrows()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_reorderRows(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    VectorIndex vIndex;
    VectorIndex vNewOrder;
    int nResults = 0;

    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    vIndex = VectorIndex(v[0].get());

    if (nResults < 2)
        throw SyntaxError(SyntaxError::TOO_FEW_ARGS, sTableName + "().reorderrows()", ".reorderrows(", ".reorderrows(");

    VectorIndex sheets(0);

    if (nResults > 2)
        sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[2].get(), sTableName);

    vNewOrder = VectorIndex(v[1].get());

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).reorderRows(vIndex,
                                                                                                               sheets.front(),
                                                                                                               vNewOrder)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "reordersheets()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_reorderSheets(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();

    VectorIndex vIndex;
    VectorIndex vNewOrder;
    int nResults = 0;

    _kernel->getMemoryManager().updateDimensionVariables(sTableName);
    _kernel->getParser().SetExpr(sMethodArguments);
    const mu::StackItem* v = _kernel->getParser().Eval(nResults);
    vIndex = _kernel->getMemoryManager().arrayToSheetIndex(v[0].get(), sTableName);

    if (nResults < 2)
        throw SyntaxError(SyntaxError::TOO_FEW_ARGS, sTableName + "().reordersheets()", ".reordersheets(", ".reordersheets(");

    vNewOrder = VectorIndex(v[1].get());

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_kernel->getMemoryManager().getTable(sTableName).reorderSheets(vIndex,
                                                                                                                 vNewOrder)));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Realizes the "stack()" method.
///
/// \param sTableName const std::string&
/// \param sMethodArguments std::string
/// \param sResultVectorName const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string tableMethod_stack(const std::string& sTableName, std::string sMethodArguments, const std::string& sResultVectorName)
{
    NumeReKernel* _kernel = NumeReKernel::getInstance();
    MemoryManager& _mem = _kernel->getMemoryManager();
    VectorIndex selectedCols(0, VectorIndex::OPEN_END);
    VectorIndex sheets(0);

    int nResults = 0;
    // TAB().stack(TAB(), {subset}={})
    std::string sStackingTable = getNextArgument(sMethodArguments, true);

    if (!sStackingTable.length() || !_mem.isTable(sStackingTable))
        throw SyntaxError(SyntaxError::TABLE_DOESNT_EXIST, sTableName + "().stack(" + sStackingTable + ")", sStackingTable, sStackingTable);

    DataAccessParser access(sStackingTable, false);
    access.evalIndices(true);

    if (sMethodArguments.length())
    {
        getDataElements(sMethodArguments,
                        _kernel->getParser(),
                        _mem);
        _kernel->getParser().SetExpr(sMethodArguments);
        const mu::StackItem* v = _kernel->getParser().Eval(nResults);
        selectedCols = _mem.arrayToIndex(v[0].get(), sTableName, 0);

        if (nResults > 1)
            sheets = _kernel->getMemoryManager().arrayToSheetIndex(v[1].get(), sTableName);
    }

    _kernel->getParser().SetInternalVar(sResultVectorName,
                                        mu::Value(_mem.getTable(sTableName).stack(_mem.getTable(access.getDataObject()),
                                                                                  access.getIndices(),
                                                                                  selectedCols,
                                                                                  sheets[0])));
    return sResultVectorName;
}


/////////////////////////////////////////////////
/// \brief Typedef for a table method
/////////////////////////////////////////////////
typedef std::string (*TableMethodImpl)(const std::string&, std::string, const std::string&);

struct TableMethod
{
    TableMethodImpl impl;
    bool wantsTables;

    TableMethod(TableMethodImpl method = nullptr, bool _wantsTables = false)
        : impl(method), wantsTables(_wantsTables)
    {
        //
    }
};


/////////////////////////////////////////////////
/// \brief Returns the declared list of table
/// methods.
///
/// \return std::map<std::string, TableMethod>
///
/////////////////////////////////////////////////
static std::map<std::string, TableMethod> getInplaceTableMethods()
{
    std::map<std::string, TableMethod> mTableMethods;

    mTableMethods["aliasof"] = tableMethod_aliasof;
    mTableMethods["anovaof"] = tableMethod_anova;
    mTableMethods["binsof"] = tableMethod_binsof;
    mTableMethods["convert"] = tableMethod_convert;
    mTableMethods["categoriesof"] = tableMethod_categories;
    mTableMethods["categorize"] = tableMethod_categorize;
    mTableMethods["countif"] = tableMethod_counteq;
    mTableMethods["describe"] = tableMethod_annotate;
    mTableMethods["replacevals"] = tableMethod_replacevals;
    mTableMethods["fndcols"] = tableMethod_findCols;
    mTableMethods["fndsheets"] = tableMethod_findSheets;
    mTableMethods["typeof"] = tableMethod_typeof;
    mTableMethods["indexof"] = tableMethod_index;
    mTableMethods["covarof"] = tableMethod_cov;
    mTableMethods["pcorrof"] = tableMethod_pcorr;
    mTableMethods["scorrof"] = tableMethod_scorr;
    mTableMethods["rankof"] = tableMethod_rank;
    mTableMethods["zscoreof"] = tableMethod_zscore;
    mTableMethods["kmeansof"] = tableMethod_kmeans;
    mTableMethods["insertcells"] = tableMethod_insertBlock;
    mTableMethods["insertcols"] = tableMethod_insertCols;
    mTableMethods["insertrows"] = tableMethod_insertRows;
    mTableMethods["insertsheets"] = tableMethod_insertSheets;
    mTableMethods["removecells"] = tableMethod_removeBlock;
    mTableMethods["removecols"] = tableMethod_removeCols;
    mTableMethods["removerows"] = tableMethod_removeRows;
    mTableMethods["removesheets"] = tableMethod_removeSheets;
    mTableMethods["reordercols"] = tableMethod_reorderCols;
    mTableMethods["reorderrows"] = tableMethod_reorderRows;
    mTableMethods["reordersheets"] = tableMethod_reorderSheets;
    mTableMethods["getunit"] = tableMethod_getunit;
    mTableMethods["setunit"] = tableMethod_setunit;
    mTableMethods["toSIunits"] = tableMethod_toSiUnits;
    mTableMethods["inSIunits"] = tableMethod_asSiUnits;
    mTableMethods["stack"] = TableMethod(tableMethod_stack, true);

    return mTableMethods;
}


/////////////////////////////////////////////////
/// \brief This function returns the first MAF
/// access in the passed sLine string.
///
/// \param sLine const std::string&
/// \param sEntity const std::string&
/// \return std::string
///
/////////////////////////////////////////////////
static std::string getMafAccessString(const std::string& sLine, const std::string& sEntity)
{
    static std::string sDelim = "+-*/^%&| ,=<>!()[]{}."; // delimiters
    static std::map<std::string, TableMethod> methods = getInplaceTableMethods();

    size_t nPos = 0;
    size_t nLastDelim = 0;
    bool mainmethod = false;

    if ((nPos = sLine.find(sEntity + ").")) != std::string::npos)
    {
        nLastDelim = nPos+sEntity.length()+1;

        // go through the string and try to find a MAF access
        for (size_t i = nPos + sEntity.length()+2; i < sLine.length(); i++)
        {
            if (sLine[i] == '(' || sLine[i] == '[' || sLine[i] == '{')
                i += getMatchingParenthesis(StringView(sLine, i)) + 1;

            if (i >= sLine.length())
            {
                // Extract the current method
                std::string lastmethod(sLine, nLastDelim+1);

                if (lastmethod.find_first_of(sDelim) != std::string::npos)
                    lastmethod.erase(lastmethod.find_first_of(sDelim));

                // Is it part of the known table methods?
                if (methods.find(lastmethod) != methods.end()
                    || lastmethod == "name"
                    || lastmethod == "shrink"
                    || lastmethod == "description")
                    return sLine.substr(nPos);

                // Is it a main MAF?
                if (std::find(sMafList, sMafList+sMafListLength, lastmethod) != sMafList+sMafListLength)
                {
                    if (mainmethod)
                        return sLine.substr(nPos, nLastDelim - nPos);
                }
                // Is it NOT a modifier?
                else if (lastmethod != "every"
                    && lastmethod != "cells"
                    && lastmethod != "slices"
                    && lastmethod != "rows"
                    && lastmethod != "lines"
                    && lastmethod != "cols"
                    && lastmethod != "grid"
                    && lastmethod != "srwin"
                    && lastmethod != "scwin")
                    return sLine.substr(nPos, nLastDelim - nPos);

                return sLine.substr(nPos);
            }

            // Where do we stop extracting methods and modifiers?
            if (sDelim.find(sLine[i]) != std::string::npos
                || i+1 == sLine.length())
            {
                // If its the last char, we need to get the full string
                bool isLastChar = i+1 == sLine.length() && sDelim.find(sLine[i]) == std::string::npos;

                // Extract the current method
                std::string lastmethod(sLine, nLastDelim+1);

                if (lastmethod.find_first_of(sDelim) != std::string::npos)
                    lastmethod.erase(lastmethod.find_first_of(sDelim));

                // Is it part of the known table methods?
                if (methods.find(lastmethod) != methods.end()
                    || lastmethod == "name"
                    || lastmethod == "shrink"
                    || lastmethod == "description")
                    return sLine.substr(nPos, i - nPos + isLastChar);

                // Is it a main MAF?
                if (std::find(sMafList, sMafList+sMafListLength, lastmethod) != sMafList+sMafListLength)
                {
                    if (mainmethod)
                        return sLine.substr(nPos, nLastDelim - nPos);

                    mainmethod = true;
                }
                // Is it NOT a modifier?
                else if (lastmethod != "every"
                    && lastmethod != "cells"
                    && lastmethod != "slices"
                    && lastmethod != "rows"
                    && lastmethod != "lines"
                    && lastmethod != "cols"
                    && lastmethod != "grid"
                    && lastmethod != "srwin"
                    && lastmethod != "scwin")
                    return sLine.substr(nPos, nLastDelim - nPos);

                // Is this the last method or the end of the string?
                if (sLine[i] != '.' || isLastChar)
                    return sLine.substr(nPos, i - nPos + isLastChar);

                nLastDelim = i;
            }
        }
    }

    // return nothing
    return "";
}


/////////////////////////////////////////////////
/// \brief This function simply returns the
/// vector name obtained from the MAF method
/// string.
///
/// \param sAccessString std::string
/// \return std::pair<std::string, bool>
///
/////////////////////////////////////////////////
static std::pair<std::string, bool> createMafVectorName(std::string sAccessString)
{
    static std::map<std::string, TableMethod> mMethods = getInplaceTableMethods();
    std::string sTableName = sAccessString.substr(0, sAccessString.find("()."));
    std::string sResultVectorName = sAccessString;
    sResultVectorName.replace(sResultVectorName.find("()"), 2, "`");
    sResultVectorName += "`";
    sResultVectorName = replaceToVectorname(sResultVectorName);

    mu::Parser& _parser = NumeReKernel::getInstance()->getParser();
    MemoryManager& _data = NumeReKernel::getInstance()->getMemoryManager();

    for (auto& method : mMethods)
    {
        if (sAccessString.compare(0,
                                  sTableName.length() + method.first.length() + 4,
                                  sTableName + "()." + method.first + "(") == 0)
        {
            std::string sMethodArguments = sAccessString.substr(sTableName.length() + method.first.length() + 3);
            sMethodArguments.erase(getMatchingParenthesis(sMethodArguments) + 1);
            sMethodArguments = sMethodArguments.substr(1, sMethodArguments.length() - 2);

            // Might be necessary to resolve the contents of columns and conversions
            if (!method.second.wantsTables)
                getDataElements(sMethodArguments,
                                _parser,
                                _data);

            return std::make_pair(method.second.impl(sTableName,
                                                     sMethodArguments,
                                                     sResultVectorName),
                                  true);
        }
    }

    if (sAccessString.find(".name") != std::string::npos)
        return std::make_pair(_parser.CreateTempVar(mu::Value(sAccessString.substr(0, sAccessString.find("().") + 2))), true);

    if (sAccessString.find(".description") != std::string::npos)
        return std::make_pair(_parser.CreateTempVar(mu::Value(_data.getTable(sAccessString.substr(0, sAccessString.find("()."))).getComment())), true);

    if (sAccessString.find(".shrink") != std::string::npos)
    {
        _data.getTable(sTableName).shrink();
        return std::make_pair("true", true);
    }

    return std::make_pair(sResultVectorName, false);
}


/////////////////////////////////////////////////
/// \brief This function returns the last token
/// of the current string, e.g. a function name,
/// etc.
///
/// \param sLine StringView
/// \return StringView
///
/////////////////////////////////////////////////
static StringView getLastToken(StringView sLine)
{
    size_t pos;

    // Strip the spaces, because the string may end with "... FUNCTION(   "
    sLine.strip();

    if (sLine.length() && sLine.back() == '(')
    {
        // Probably a function name here
        pos = sLine.find_last_of(" !%&|<>=?:.,/*-+^(){}#", sLine.length() - 2);

        if (pos == std::string::npos)
            return sLine;

        // Remove leading characters including the found
        // operator
        sLine.trim_front(pos + 1);
        return sLine;
    }

    // Can be every thing else
    pos = sLine.find_last_of(" !%&|<>=?:.,/*-+^(){}#");

    if (pos == std::string::npos)
        return sLine;

    // Remove leading characters including the found
    // operator
    sLine.trim_front(pos + 1);
    return sLine;
}


/////////////////////////////////////////////////
/// \brief This function extracts a portion of a
/// table and returns it to the calling function.
/// The returned pointer may as well be a
/// nullptr, if the selectd table does not exist.
///
/// \param sCmd const std::string&
/// \param _accessParser DataAccessParser&
/// \param nDesiredCols int
/// \param bSort bool
/// \return Memory*
///
/////////////////////////////////////////////////
Table* extractRange(const std::string& sCmd, DataAccessParser& _accessParser, int nDesiredCols, bool bSort)
{
    // Validize the obtained index sets
    if (!isValidIndexSet(_accessParser.getIndices()))
        throw SyntaxError(SyntaxError::TABLE_DOESNT_EXIST, sCmd, _accessParser.getDataObject() + "(", _accessParser.getDataObject() + "()");

    // Select the number of relevant columns
    if (nDesiredCols > 0 && _accessParser.getIndices().col.isOpenEnd())
        _accessParser.getIndices().col.setRange(0, _accessParser.getIndices().col.front() + nDesiredCols - 1);
    else if (nDesiredCols == 2 && _accessParser.getIndices().col.numberOfNodes() == 2u)
    {
        // Check number of nodes and convert the columns to an explicit two-element vector,
        // if the user did not pass an open-end index set
        Indices& _idx = _accessParser.getIndices();
        _idx.col = VectorIndex(std::vector<int>({_idx.col.front(), _idx.col.last()}));
    }

    // Evaluate the number of rows, if necessary
    _accessParser.evalIndices();

    Table& table = NumeReKernel::getInstance()->getMemoryManager().getTable(_accessParser.getDataObject());

    Table* _extract = table.extractRange(_accessParser.getIndices().row, _accessParser.getIndices().col, _accessParser.getIndices().layer);

    if (bSort)
        _extract->sortElements(VectorIndex(0, _extract->getRows()-1),
                               VectorIndex(0, _extract->getCols()-1),
                               VectorIndex(0, _extract->getSheets()-1),
                               "-c=1[2:]");

    return _extract;
}


/////////////////////////////////////////////////
/// \brief This function will return the access
/// parser instance for the current expression
/// validate, whether the expression is actual
/// resolveable.
///
/// \param sExpression StringView
/// \return DataAccessParser
///
/////////////////////////////////////////////////
DataAccessParser getAccessParserForPlotAndFit(StringView sExpression)
{
    // Search for tables and clusters
    DataAccessParser _accessParser(sExpression, false);

    if (!_accessParser.getDataObject().length())
        throw SyntaxError(SyntaxError::TABLE_DOESNT_EXIST, sExpression.to_string(), SyntaxError::invalid_position);

    if (!isValidIndexSet(_accessParser.getIndices()))
        throw SyntaxError(SyntaxError::INVALID_INDEX, sExpression.to_string(), SyntaxError::invalid_position, _accessParser.getIndices().row.to_string() + ", " + _accessParser.getIndices().col.to_string());

    return _accessParser;
}


/////////////////////////////////////////////////
/// \brief This function will calculate the
/// indices from the passed data expression and
/// return them optimized for the plotting and
/// the fitting algorithm.
///
/// \param sExpression const std::string&
/// \param sDataTable std::string&
/// \param nColumns int&
/// \param openEnd bool&
/// \param isCluster bool&
/// \return Indices
///
/////////////////////////////////////////////////
Indices getIndicesForPlotAndFit(const std::string& sExpression, std::string& sDataTable, int& nColumns, bool& openEnd, bool& isCluster)
{
    Indices _idx;
    openEnd = false;
    isCluster = false;
    sDataTable = "data";

    // Search for tables and clusters
    DataAccessParser _accessParser = getAccessParserForPlotAndFit(sExpression);

    sDataTable = _accessParser.getDataObject();
    _idx = _accessParser.getIndices();
    isCluster = _accessParser.isCluster();

    // Determine the number of passed columns and
    // whether the user left an open end in the column
    // index list
    if (_idx.col.numberOfNodes() > 2)
        nColumns = _idx.col.numberOfNodes();
    else
    {
        nColumns = _idx.col.numberOfNodes();
        openEnd = _idx.col.isOpenEnd();

        if (isCluster)
            nColumns = 1;
    }

    return _idx;
}


/////////////////////////////////////////////////
/// \brief This function checks, whether the
/// passed expression is non-empty (i.e. it
/// contains more than white spaces).
///
/// \param sExpr StringView
/// \return bool
///
/////////////////////////////////////////////////
bool isNotEmptyExpression(StringView sExpr)
{
    if (!sExpr.length())
        return false;

    return sExpr.find_first_not_of(' ') != std::string::npos;
}


/////////////////////////////////////////////////
/// \brief This function checks, whether the
/// argument located between sLeft and sRight is
/// part of a multi-argument function.
///
/// \param sLeft StringView
/// \param sRight StringView
/// \return bool
///
/////////////////////////////////////////////////
bool parser_CheckMultArgFunc(StringView sLeft, StringView sRight)
{
    // Get the last token form the left side (can be the name of a function, for example)
    StringView sFunc = getLastToken(sLeft);

    // If it doesn't end with a parenthesis, it cannot be a function
    if (!sFunc.length() || sFunc.back() != '(')
        return false;

    bool bCMP = false;

    // examine the first non-whitespace character of the right side:
    // - if it is a parenthesis, then simply break
    // - if it is a comma, then try to find the next parenthesis. If it exists, it can be a compare-like function signature
    for (size_t i = 0; i < sRight.length(); i++)
    {
        if (sRight[i] != ' ')
        {
            if (sRight[i] == ')')
                break;
            else if (sRight[i] == ',')
            {
                if (sRight.find(')', i + 1) != std::string::npos)
                    bCMP = true;
                else
                    return false;
                break;
            }
        }
    }

    // Now compare sFunc with the possible multi-argument functions
    if (sFunc == "max(" && !bCMP)
        return true;
    else if (sFunc == "min(" && !bCMP)
        return true;
    else if (sFunc == "sum(" && !bCMP)
        return true;
    else if (sFunc == "avg(" && !bCMP)
        return true;
    else if (sFunc == "num(" && !bCMP)
        return true;
    else if (sFunc == "cnt(" && !bCMP)
        return true;
    else if (sFunc == "med(" && !bCMP)
        return true;
    else if (sFunc == "pct(" && bCMP)
        return true;
    else if (sFunc == "std(" && !bCMP)
        return true;
    else if (sFunc == "prd(" && !bCMP)
        return true;
    else if (sFunc == "and(" && !bCMP)
        return true;
    else if (sFunc == "or(" && !bCMP)
        return true;
    else if (sFunc == "xor(" && !bCMP)
        return true;
    else if (sFunc == "cmp(" && bCMP)
        return true;
    else if (sFunc == "norm(" && !bCMP)
        return true;
    else
        return false;
}


/////////////////////////////////////////////////
/// \brief Returns the accessed data grid
/// dimensions.
///
/// \param _idx const Indices&
/// \param sTableName const std::string&
/// \return std::vector<size_t>
///
/////////////////////////////////////////////////
std::vector<size_t> getDataGridDimensions(const Indices& _idx, const std::string& sTableName)
{
    MemoryManager& _manager = NumeReKernel::getInstance()->getMemoryManager();
    std::vector<size_t> sizes(3, 1);

    if (_manager.isTable(sTableName))
    {
        sizes[0] = _manager.cnt(sTableName, _idx.row, _idx.col[0], _idx.layer[0]).real();
        sizes[1] = _manager.cnt(sTableName, _idx.row, _idx.col[1], _idx.layer[0]).real();

        if (_idx.layer.size() > 1)
            sizes[2] = _manager.cnt(sTableName, _idx.row, _idx.col[2], _idx.layer[0]).real();
    }

    return sizes;
}

